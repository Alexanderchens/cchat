#include "GatewayService.h"
#include "ServerSocket.h"
#include "ClientConnection.h"
#include "ConnectionManager.h"
#include "GrpcClientManager.h"
#include "ConsulClient.h"
#include "Logger.h"
#include "Message.h"
#include "RedisClient.h"
#include "auth.grpc.pb.h"
#include "message.grpc.pb.h"
#include "group.grpc.pb.h"
#include "user.grpc.pb.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>
#include <sstream>
#include <vector>
#include <algorithm>
#include <thread>
#include <chrono>
#include <thread>
#include <cctype>

namespace chat {
namespace gateway {

GatewayService::GatewayService(int tcp_port, int grpc_port)
    : tcp_port_(tcp_port)
    , grpc_port_(grpc_port)
    , running_(false) {
}

GatewayService::~GatewayService() {
    stop();
}

bool GatewayService::start() {
    try {
        // 初始化组件
        server_socket_ = std::make_unique<ServerSocket>(tcp_port_);
        conn_mgr_ = &ConnectionManager::getInstance();  // 使用单例
        grpc_client_mgr_ = std::make_unique<GrpcClientManager>();
        consul_client_ = std::make_unique<ConsulClient>("localhost", 8500);
        redis_client_ = std::make_unique<chat::common::RedisClient>("localhost", 6379);
        
        // 连接Redis
        if (!redis_client_->connect()) {
            LOG_ERROR("Failed to connect to Redis");
            return false;
        }
        
        // 启动TCP服务器
        if (!server_socket_->start()) {
            LOG_ERROR("Failed to start TCP server");
            return false;
        }
        
        // 启动消息订阅者
        startMessageSubscriber();
        
        // 注册到Consul
        registerToConsul();
        
        running_ = true;
        LOG_INFO("Gateway Service started successfully");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in GatewayService::start(): " + std::string(e.what()));
        return false;
    }
}

void GatewayService::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    // 停止消息订阅者
    stopMessageSubscriber();
    
    // 停止接受新连接
    if (server_socket_) {
        server_socket_->stop();
    }
    
    // 等待工作线程完成
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    worker_threads_.clear();
    
    // 断开Redis连接
    if (redis_client_) {
        redis_client_->disconnect();
    }
    
    LOG_INFO("Gateway Service stopped");
}

void GatewayService::run() {
    LOG_INFO("Gateway Service is running, accepting connections...");
    
    while (running_) {
        try {
            // 接受新连接
            auto conn = server_socket_->acceptConnection();
            if (conn) {
                LOG_INFO("New client connection: " + conn->getClientId());
                
                // 创建工作线程处理连接
                worker_threads_.emplace_back(
                    &GatewayService::handleClientConnection, this, conn
                );
            }
        } catch (const std::exception& e) {
            if (running_) {
                LOG_ERROR("Error accepting connection: " + std::string(e.what()));
            }
        }
    }
}

void GatewayService::registerToConsul() {
    if (!consul_client_) {
        LOG_WARN("ConsulClient not initialized, skipping registration");
        return;
    }
    
    // 获取本机IP地址（简化版本，使用localhost）
    std::string host = "localhost";
    int port = tcp_port_;
    std::string service_id = "gateway-service-1";
    std::string service_name = "gateway-service";
    
    std::vector<std::string> tags = {"gateway", "tcp"};
    
    if (consul_client_->registerService(service_name, service_id, host, port, tags)) {
        LOG_INFO("Successfully registered Gateway Service to Consul");
    } else {
        LOG_WARN("Failed to register Gateway Service to Consul (Consul may not be running, this is OK)");
    }
}

void GatewayService::handleClientConnection(std::shared_ptr<ClientConnection> conn) {
    LOG_INFO("Handling client connection: " + conn->getClientId());
    
    // 添加到连接管理器
    conn_mgr_->addConnection(conn);
    
    // 处理消息
    processClientMessages(conn);
    
    LOG_INFO("Client connection closed: " + conn->getClientId());
}

void GatewayService::processClientMessages(std::shared_ptr<ClientConnection> conn) {
    while (conn->isConnected() && running_) {
        try {
            auto msg = conn->receiveMessage();
            if (!msg) {
                break;
            }
            
            // 处理消息并路由到后端服务
            handleMessage(*msg, conn);
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error processing message: " + std::string(e.what()));
            break;
        }
    }
    
    conn->close();
    conn_mgr_->removeConnection(conn->getClientId());
}

void GatewayService::handleMessage(const chat::common::Message& msg, 
                                   std::shared_ptr<ClientConnection> conn) {
    using namespace chat::common;
    
    switch (msg.getType()) {
        case MessageType::LOGIN_REQUEST: {
            handleLoginRequest(msg, conn);
            break;
        }
        case MessageType::REGISTER_REQUEST: {
            handleRegisterRequest(msg, conn);
            break;
        }
        case MessageType::LOGOUT_REQUEST: {
            handleLogoutRequest(msg, conn);
            break;
        }
        case MessageType::PRIVATE_MESSAGE: {
            handlePrivateMessage(msg, conn);
            break;
        }
        case MessageType::GROUP_MESSAGE: {
            handleGroupMessage(msg, conn);
            break;
        }
        case MessageType::GROUP_CREATE_REQUEST: {
            handleGroupCreateRequest(msg, conn);
            break;
        }
        case MessageType::GROUP_JOIN_REQUEST: {
            handleGroupJoinRequest(msg, conn);
            break;
        }
        case MessageType::GROUP_LEAVE_REQUEST: {
            handleGroupLeaveRequest(msg, conn);
            break;
        }
        case MessageType::GROUP_LIST_REQUEST: {
            handleGroupListRequest(msg, conn);
            break;
        }
        case MessageType::GROUP_MEMBERS_REQUEST: {
            handleGroupMembersRequest(msg, conn);
            break;
        }
        case MessageType::USER_LIST_REQUEST: {
            handleUserListRequest(msg, conn);
            break;
        }
        case MessageType::HISTORY_REQUEST: {
            handleHistoryRequest(msg, conn);
            break;
        }
        default: {
            LOG_WARN("Unknown message type: " + std::to_string(static_cast<int>(msg.getType())));
            sendErrorResponse(conn, "Unknown message type");
            break;
        }
    }
}

void GatewayService::handleLoginRequest(const chat::common::Message& msg,
                                       std::shared_ptr<ClientConnection> conn) {
    // 解析登录请求
    // 客户端发送格式: from=username, content=password
    std::string username = msg.getFrom();
    std::string password = msg.getContent();
    
    if (username.empty() || password.empty()) {
        sendErrorResponse(conn, "Invalid login request: username or password is empty");
        return;
    }
    
    // 如果已经登录，拒绝新的登录请求，要求先logout
    if (!conn->getToken().empty()) {
        std::string current_username = conn->getClientId();
        LOG_INFO("User already logged in as " + current_username + ", rejecting new login request");
        sendErrorResponse(conn, "You are already logged in as '" + current_username + "'. Please logout first before logging in with another account.");
        return;
    }
    
    // 调用Auth Service
    auto auth_client = grpc_client_mgr_->getAuthClient();
    // 注意：getAuthClient() 总是返回有效的 shared_ptr，即使服务不可用
    // 需要通过 gRPC 调用的状态来判断服务是否可用
    
    chat::auth::LoginRequest request;
    request.set_username(username);
    request.set_password(password);
    request.set_client_id(conn->getClientId());
    
    chat::auth::LoginResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    
    grpc::Status status = auth_client->Login(&context, request, &response);
    
    // 检查 gRPC 调用是否成功
    if (!status.ok() && status.error_code() == grpc::StatusCode::UNAVAILABLE) {
        LOG_ERROR("Auth service unavailable: " + status.error_message());
        sendErrorResponse(conn, "Auth service unavailable. Please try again later.");
        return;
    }
    
    // 发送响应
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::LOGIN_RESPONSE);
    reply.setFrom("server");
    reply.setTo(username);
    
    if (status.ok() && response.success()) {
        // 检查是否有相同用户名的连接（单端登录限制）
        auto existing_conn = conn_mgr_->getConnection(username);
        if (existing_conn && existing_conn != conn && existing_conn->isConnected()) {
            LOG_INFO("User " + username + " is already logged in from another client, forcing logout");
            
            // 发送通知消息给旧连接，告知有其他端登录
            chat::common::Message notification;
            notification.setType(chat::common::MessageType::SYSTEM_NOTIFICATION);
            notification.setFrom("server");
            notification.setTo(username);
            notification.setContent("Your account has been logged in from another device. You have been logged out.");
            existing_conn->sendMessage(notification);
            
            // 调用Auth Service登出旧连接
            auto auth_client_for_logout = grpc_client_mgr_->getAuthClient();
            if (auth_client_for_logout) {
                chat::auth::LogoutRequest logout_req;
                logout_req.set_username(username);
                logout_req.set_token(existing_conn->getToken());
                
                chat::auth::LogoutResponse logout_resp;
                grpc::ClientContext logout_ctx;
                auto auth_stub = auth_client_for_logout.get();
                auth_stub->Logout(&logout_ctx, logout_req, &logout_resp);
            }
            
            // 更新旧连接的在线状态
            auto user_client_for_logout = grpc_client_mgr_->getUserClient();
            if (user_client_for_logout) {
                chat::user::UpdateUserStatusRequest status_req;
                status_req.set_username(username);
                status_req.set_is_online(false);
                
                chat::user::UpdateUserStatusResponse status_resp;
                grpc::ClientContext status_ctx;
                auto user_stub = user_client_for_logout.get();
                user_stub->UpdateUserStatus(&status_ctx, status_req, &status_resp);
            }
            
            // 清除旧连接的token并移除连接
            existing_conn->setToken("");
            conn_mgr_->removeConnection(username);
            
            LOG_INFO("Forced logout for user " + username + " due to new login from another device");
        }
        
        // 格式: success|token
        reply.setContent("success|" + response.token());
        
        // 保存用户映射和token
        conn->setClientId(username);
        conn->setToken(response.token());
        conn_mgr_->addConnection(conn);
        
        // 更新用户在线状态
        auto user_client = grpc_client_mgr_->getUserClient();
        if (user_client) {
            chat::user::UpdateUserStatusRequest status_req;
            status_req.set_username(username);
            status_req.set_is_online(true);
            
            chat::user::UpdateUserStatusResponse status_resp;
            grpc::ClientContext status_ctx;
            auto user_stub = user_client.get();
            user_stub->UpdateUserStatus(&status_ctx, status_req, &status_resp);
        }
    } else {
        // 格式: error|error_message
        std::string error_msg = status.ok() ? response.message() : status.error_message();
        reply.setContent("error|" + error_msg);
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleRegisterRequest(const chat::common::Message& msg,
                                          std::shared_ptr<ClientConnection> conn) {
    // 解析注册请求
    // 客户端发送格式: from=username, content=password
    std::string username = msg.getFrom();
    std::string password = msg.getContent();
    
    if (username.empty() || password.empty()) {
        sendErrorResponse(conn, "Invalid register request: username or password is empty");
        return;
    }
    
    // 调用Auth Service
    auto auth_client = grpc_client_mgr_->getAuthClient();
    if (!auth_client) {
        sendErrorResponse(conn, "Auth service unavailable");
        return;
    }
    
    auto stub = auth_client.get();
    
    chat::auth::RegisterRequest request;
    request.set_username(username);
    request.set_password(password);
    
    chat::auth::RegisterResponse response;
    grpc::ClientContext context;
    grpc::Status status = stub->Register(&context, request, &response);
    
    // 发送响应
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::REGISTER_RESPONSE);
    reply.setFrom("server");
    reply.setTo(username);
    
    if (status.ok() && response.success()) {
        // 格式: success|message (与客户端解析格式一致)
        reply.setContent("success|" + response.message());
    } else {
        // 格式: error|error_message (与客户端解析格式一致)
        std::string error_msg = status.ok() ? response.message() : status.error_message();
        reply.setContent("error|" + error_msg);
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleLogoutRequest(const chat::common::Message& msg,
                                        std::shared_ptr<ClientConnection> conn) {
    std::string username = msg.getFrom();
    
    // 调用Auth Service
    auto auth_client = grpc_client_mgr_->getAuthClient();
    if (auth_client) {
        chat::auth::LogoutRequest request;
        request.set_username(username);
        request.set_token(conn->getToken());
        
        chat::auth::LogoutResponse response;
        grpc::ClientContext context;
        auto auth_stub = auth_client.get();
        auth_stub->Logout(&context, request, &response);
    }
    
    // 发送响应
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::LOGOUT_RESPONSE);
    reply.setFrom("server");
    reply.setTo(username);
    reply.setContent("success");
    
    conn->sendMessage(reply);
    
    // 清除登录状态和token，但不关闭连接，允许用户重新登录
    conn->setToken("");
    conn->setClientId(conn->getClientId()); // 保持原始client_id
    conn_mgr_->removeConnection(username);  // 从用户映射中移除，但连接仍然存在
    
    // 不关闭连接，保持TCP连接，允许用户重新登录
    LOG_INFO("User logged out: " + username + ", connection kept for re-login");
}

void GatewayService::handlePrivateMessage(const chat::common::Message& msg,
                                         std::shared_ptr<ClientConnection> conn) {
    // 验证用户是否已登录
    if (conn->getToken().empty()) {
        sendErrorResponse(conn, "Not authenticated. Please login first.");
        return;
    }
    
    // 调用Message Service
    auto msg_client = grpc_client_mgr_->getMessageClient();
    if (!msg_client) {
        sendErrorResponse(conn, "Message service unavailable");
        return;
    }
    
    // 获取发送者用户名：优先使用消息中的from字段，如果为空则使用连接的client_id（即用户名）
    std::string from_user = msg.getFrom();
    std::string client_id = conn->getClientId();
    LOG_INFO("handlePrivateMessage: msg.getFrom()='" + from_user + "', conn->getClientId()='" + client_id + "'");
    
    if (from_user.empty()) {
        from_user = client_id;
        LOG_INFO("handlePrivateMessage: from_user was empty, using client_id: '" + from_user + "'");
    }
    
    chat::message::SendMessageRequest request;
    request.set_from_user(from_user);
    LOG_INFO("handlePrivateMessage: sending message from '" + from_user + "' to '" + msg.getTo() + "'");
    request.set_to_user(msg.getTo());
    request.set_content(msg.getContent());
    request.set_type(chat::message::MessageType::PRIVATE_MESSAGE);
    request.set_timestamp(msg.getTimestamp());
    
    chat::message::SendMessageResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    auto msg_stub = msg_client.get();
    grpc::Status status = msg_stub->SendMessage(&context, request, &response);
    
    if (status.ok() && response.success()) {
        // 如果目标用户在线，直接推送消息（保证实时性）
        // 同时消息也会通过Redis channel推送（用于离线消息和跨实例推送）
        auto target_conn = conn_mgr_->getConnection(msg.getTo());
        if (target_conn && target_conn->isConnected()) {
            // 创建接收消息（设置from字段）
            chat::common::Message received_msg = msg;
            received_msg.setFrom(from_user);
            target_conn->sendMessage(received_msg);
            LOG_INFO("Directly pushed private message from '" + from_user + "' to '" + msg.getTo() + "'");
        }
        
        // 发送ACK
        chat::common::Message ack;
        ack.setType(chat::common::MessageType::MESSAGE_ACK);
        ack.setFrom("server");
        ack.setTo(from_user);
        ack.setContent(response.message_id());
        conn->sendMessage(ack);
    } else {
        sendErrorResponse(conn, "Failed to send message: " + 
                         (status.ok() ? response.message() : status.error_message()));
    }
}

void GatewayService::handleGroupMessage(const chat::common::Message& msg,
                                       std::shared_ptr<ClientConnection> conn) {
    // 验证用户是否已登录
    if (conn->getToken().empty()) {
        sendErrorResponse(conn, "Not authenticated. Please login first.");
        return;
    }
    
    // 调用Message Service
    auto msg_client = grpc_client_mgr_->getMessageClient();
    if (!msg_client) {
        sendErrorResponse(conn, "Message service unavailable");
        return;
    }
    
    // 获取发送者用户名：优先使用消息中的from字段，如果为空则使用连接的client_id（即用户名）
    std::string from_user = msg.getFrom();
    if (from_user.empty()) {
        from_user = conn->getClientId();
    }
    
    chat::message::SendMessageRequest request;
    request.set_from_user(from_user);
    request.set_group_id(msg.getTo()); // 群组ID在to字段
    request.set_content(msg.getContent());
    request.set_type(chat::message::MessageType::GROUP_MESSAGE);
    request.set_timestamp(msg.getTimestamp());
    
    chat::message::SendMessageResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    auto msg_stub = msg_client.get();
    grpc::Status status = msg_stub->SendMessage(&context, request, &response);
    
    if (status.ok() && response.success()) {
        // 获取群组成员列表并推送消息
        auto group_client = grpc_client_mgr_->getGroupClient();
        if (group_client) {
            chat::group::GetGroupMembersRequest members_req;
            members_req.set_group_id(msg.getTo());
            
            chat::group::GetGroupMembersResponse members_resp;
            grpc::ClientContext members_ctx;
            auto group_stub = group_client.get();
            grpc::Status members_status = group_stub->GetGroupMembers(&members_ctx, members_req, &members_resp);
            
            if (members_status.ok()) {
                // 向所有成员推送消息（除了发送者）
                for (int i = 0; i < members_resp.members_size(); ++i) {
                    std::string member_username = members_resp.members(i).username();
                    if (member_username != from_user) {
                        auto member_conn = conn_mgr_->getConnection(member_username);
                        if (member_conn && member_conn->isConnected()) {
                            chat::common::Message group_msg = msg;
                            group_msg.setFrom(from_user);
                            member_conn->sendMessage(group_msg);
                        }
                    }
                }
            }
        }
        
        // 发送ACK
        chat::common::Message ack;
        ack.setType(chat::common::MessageType::MESSAGE_ACK);
        ack.setFrom("server");
        ack.setTo(from_user);
        ack.setContent(response.message_id());
        conn->sendMessage(ack);
    } else {
        sendErrorResponse(conn, "Failed to send group message: " + 
                         (status.ok() ? response.message() : status.error_message()));
    }
}

void GatewayService::handleGroupCreateRequest(const chat::common::Message& msg,
                                             std::shared_ptr<ClientConnection> conn) {
    // 验证用户是否已登录
    if (conn->getToken().empty()) {
        sendErrorResponse(conn, "Not authenticated. Please login first.");
        return;
    }
    
    // 解析群组名称和描述
    std::string content = msg.getContent();
    size_t pos = content.find('|');
    std::string group_name = (pos != std::string::npos) ? content.substr(0, pos) : content;
    std::string description = (pos != std::string::npos) ? content.substr(pos + 1) : "";
    
    // 如果没有设置from，使用连接的用户名
    std::string creator = msg.getFrom();
    if (creator.empty()) {
        creator = conn->getClientId();
    }
    
    auto group_client = grpc_client_mgr_->getGroupClient();
    if (!group_client) {
        sendErrorResponse(conn, "Group service unavailable");
        return;
    }
    
    chat::group::CreateGroupRequest request;
    request.set_group_name(group_name);
    request.set_description(description);
    request.set_creator(creator);
    
    chat::group::CreateGroupResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    auto group_stub = group_client.get();
    grpc::Status status = group_stub->CreateGroup(&context, request, &response);
    
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::GROUP_CREATE_RESPONSE);
    reply.setFrom("server");
    reply.setTo(msg.getFrom());
    
    if (status.ok() && response.success()) {
        reply.setContent("success|" + response.group_id());
    } else {
        reply.setContent("error|" + (status.ok() ? "" : status.error_message()));
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleGroupJoinRequest(const chat::common::Message& msg,
                                           std::shared_ptr<ClientConnection> conn) {
    auto group_client = grpc_client_mgr_->getGroupClient();
    if (!group_client) {
        sendErrorResponse(conn, "Group service unavailable");
        return;
    }
    
    chat::group::JoinGroupRequest request;
    request.set_group_id(msg.getTo());
    request.set_username(msg.getFrom());
    
    chat::group::JoinGroupResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    auto group_stub = group_client.get();
    grpc::Status status = group_stub->JoinGroup(&context, request, &response);
    
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::GROUP_JOIN_RESPONSE);
    reply.setFrom("server");
    reply.setTo(msg.getFrom());
    
    if (status.ok() && response.success()) {
        reply.setContent("success");
    } else {
        reply.setContent("error|" + (status.ok() ? "" : status.error_message()));
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleGroupLeaveRequest(const chat::common::Message& msg,
                                            std::shared_ptr<ClientConnection> conn) {
    auto group_client = grpc_client_mgr_->getGroupClient();
    if (!group_client) {
        sendErrorResponse(conn, "Group service unavailable");
        return;
    }
    
    chat::group::LeaveGroupRequest request;
    request.set_group_id(msg.getTo());
    request.set_username(msg.getFrom());
    
    chat::group::LeaveGroupResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    auto group_stub = group_client.get();
    grpc::Status status = group_stub->LeaveGroup(&context, request, &response);
    
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::GROUP_LEAVE_RESPONSE);
    reply.setFrom("server");
    reply.setTo(msg.getFrom());
    
    if (status.ok() && response.success()) {
        reply.setContent("success");
    } else {
        reply.setContent("error|" + (status.ok() ? "" : status.error_message()));
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleGroupListRequest(const chat::common::Message& msg,
                                           std::shared_ptr<ClientConnection> conn) {
    auto group_client = grpc_client_mgr_->getGroupClient();
    if (!group_client) {
        sendErrorResponse(conn, "Group service unavailable");
        return;
    }
    
    chat::group::GetUserGroupsRequest request;
    request.set_username(msg.getFrom());
    
    chat::group::GetUserGroupsResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    auto group_stub = group_client.get();
    grpc::Status status = group_stub->GetUserGroups(&context, request, &response);
    
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::GROUP_LIST_RESPONSE);
    reply.setFrom("server");
    reply.setTo(msg.getFrom());
    
    if (status.ok() && response.success()) {
        // 格式: group_id1|group_name1,group_id2|group_name2,...
        std::ostringstream oss;
        for (int i = 0; i < response.groups_size(); ++i) {
            if (i > 0) oss << ",";
            oss << response.groups(i).group_id() << "|" << response.groups(i).group_name();
        }
        reply.setContent("success|" + oss.str());
    } else {
        reply.setContent("error|" + (status.ok() ? "" : status.error_message()));
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleGroupMembersRequest(const chat::common::Message& msg,
                                               std::shared_ptr<ClientConnection> conn) {
    // 验证用户是否已登录
    if (conn->getToken().empty()) {
        sendErrorResponse(conn, "Not authenticated. Please login first.");
        return;
    }
    
    auto group_client = grpc_client_mgr_->getGroupClient();
    if (!group_client) {
        sendErrorResponse(conn, "Group service unavailable");
        return;
    }
    
    std::string group_id = msg.getTo();
    if (group_id.empty()) {
        sendErrorResponse(conn, "Group ID is required");
        return;
    }
    
    chat::group::GetGroupMembersRequest request;
    request.set_group_id(group_id);
    
    chat::group::GetGroupMembersResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    auto group_stub = group_client.get();
    grpc::Status status = group_stub->GetGroupMembers(&context, request, &response);
    
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::GROUP_MEMBERS_RESPONSE);
    reply.setFrom("server");
    reply.setTo(msg.getFrom());
    
    if (status.ok() && response.success()) {
        // 格式: success|username1|role1|joined_at1,username2|role2|joined_at2,...
        std::ostringstream oss;
        oss << "success|";
        for (int i = 0; i < response.members_size(); ++i) {
            if (i > 0) oss << ",";
            const auto& member = response.members(i);
            oss << member.username() << "|" << member.role() << "|" << member.joined_at();
        }
        reply.setContent(oss.str());
    } else {
        reply.setContent("error|" + (status.ok() ? "Failed to get group members" : status.error_message()));
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleUserListRequest(const chat::common::Message& msg,
                                          std::shared_ptr<ClientConnection> conn) {
    auto user_client = grpc_client_mgr_->getUserClient();
    if (!user_client) {
        sendErrorResponse(conn, "User service unavailable");
        return;
    }
    
    chat::user::GetOnlineUsersRequest request;
    
    chat::user::GetOnlineUsersResponse response;
    grpc::ClientContext context;
    // 设置超时时间（5秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    auto user_stub = user_client.get();
    grpc::Status status = user_stub->GetOnlineUsers(&context, request, &response);
    
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::USER_LIST_RESPONSE);
    reply.setFrom("server");
    reply.setTo(msg.getFrom());
    
    if (status.ok() && response.success()) {
        // 格式: user1,user2,user3,...
        std::ostringstream oss;
        for (int i = 0; i < response.usernames_size(); ++i) {
            if (i > 0) oss << ",";
            oss << response.usernames(i);
        }
        reply.setContent("success|" + oss.str());
    } else {
        reply.setContent("error|" + (status.ok() ? "" : status.error_message()));
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleHistoryRequest(const chat::common::Message& msg,
                                         std::shared_ptr<ClientConnection> conn) {
    // 验证用户是否已登录
    if (conn->getToken().empty()) {
        sendErrorResponse(conn, "Not authenticated. Please login first.");
        return;
    }
    
    // 解析请求内容: "target_user|group_id|limit|group_name"
    std::string content = msg.getContent();
    std::istringstream iss(content);
    std::string token;
    std::vector<std::string> parts;
    
    while (std::getline(iss, token, '|')) {
        parts.push_back(token);
    }
    
    std::string target_user;
    std::string group_id;
    std::string group_name;
    int limit = 50;
    
    if (parts.size() >= 1) {
        target_user = parts[0];
    }
    if (parts.size() >= 2) {
        group_id = parts[1];
    }
    if (parts.size() >= 3) {
        limit = std::stoi(parts[2]);
        if (limit <= 0 || limit > 500) {
            limit = 50;
        }
    }
    if (parts.size() >= 4) {
        group_name = parts[3];
    }
    
    if (group_id.empty() && !group_name.empty()) {
        std::string resolved_group_id = resolveGroupIdByName(group_name, msg.getFrom());
        if (!resolved_group_id.empty()) {
            group_id = resolved_group_id;
            target_user.clear();
        } else if (target_user.empty()) {
            sendErrorResponse(conn, "Group '" + group_name + "' not found or you are not a member.");
            return;
        }
    }
    
    // 调用Message Service获取历史消息
    auto msg_client = grpc_client_mgr_->getMessageClient();
    if (!msg_client) {
        sendErrorResponse(conn, "Message service unavailable");
        return;
    }
    
    chat::message::GetHistoryRequest request;
    request.set_from_user(msg.getFrom());
    if (!target_user.empty()) {
        request.set_to_user(target_user);
    }
    if (!group_id.empty()) {
        request.set_group_id(group_id);
    }
    request.set_limit(limit);
    
    // 验证参数：如果既没有target_user也没有group_id，则报错
    if (target_user.empty() && group_id.empty()) {
        sendErrorResponse(conn, "Please specify a user, group_id, or group name. Usage: /history <user|group_id|#group_name>");
        return;
    }
    
    chat::message::GetHistoryResponse response;
    grpc::ClientContext context;
    // 设置超时时间（10秒）
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
    auto msg_stub = msg_client.get();
    grpc::Status status = msg_stub->GetMessageHistory(&context, request, &response);
    
    // 构建响应消息
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::HISTORY_RESPONSE);
    reply.setFrom("server");
    reply.setTo(msg.getFrom());
    
    if (status.ok() && response.success()) {
        // 格式: "success|message1\nmessage2\n..."
        // 每个消息格式: "from|to|group_id|content|timestamp|type"
        std::ostringstream oss;
        oss << "success|";
        for (int i = 0; i < response.messages_size(); ++i) {
            const auto& history_msg = response.messages(i);
            if (i > 0) oss << "\n"; // 使用换行符分隔消息
            oss << history_msg.from_user() << "|"
                << history_msg.to_user() << "|"
                << history_msg.group_id() << "|"
                << history_msg.content() << "|"
                << history_msg.timestamp() << "|"
                << static_cast<int>(history_msg.type());
        }
        reply.setContent(oss.str());
    } else {
        std::string error_msg;
        if (!status.ok()) {
            error_msg = status.error_message();
        } else if (!response.success()) {
            error_msg = "Failed to get message history";
        } else {
            error_msg = "Unknown error";
        }
        reply.setContent("error|" + error_msg);
    }
    
    conn->sendMessage(reply);
}

std::string GatewayService::resolveGroupIdByName(const std::string& group_name,
                                                 const std::string& requester) {
    if (group_name.empty() || requester.empty()) {
        return "";
    }
    
    auto group_client = grpc_client_mgr_->getGroupClient();
    if (!group_client) {
        LOG_WARN("Group service client unavailable while resolving group name");
        return "";
    }
    
    auto trim = [](const std::string& value) {
        auto begin = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
            return std::isspace(ch);
        });
        auto end = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
            return std::isspace(ch);
        }).base();
        if (begin >= end) {
            return std::string();
        }
        return std::string(begin, end);
    };
    
    auto normalize = [&](const std::string& value) {
        std::string trimmed = trim(value);
        std::string lowered(trimmed.size(), '\0');
        std::transform(trimmed.begin(), trimmed.end(), lowered.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        return lowered;
    };
    
    std::string normalized_target = normalize(group_name);
    if (normalized_target.empty()) {
        return "";
    }
    
    chat::group::GetUserGroupsRequest group_req;
    group_req.set_username(requester);
    
    chat::group::GetUserGroupsResponse group_resp;
    grpc::ClientContext ctx;
    ctx.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
    
    auto group_stub = group_client.get();
    grpc::Status status = group_stub->GetUserGroups(&ctx, group_req, &group_resp);
    if (!status.ok() || !group_resp.success()) {
        LOG_WARN("Failed to fetch group list for user " + requester +
                 " while resolving group name '" + group_name + "'" +
                 (status.ok() ? "" : (": " + status.error_message())));
        return "";
    }
    
    for (const auto& group_info : group_resp.groups()) {
        if (normalize(group_info.group_name()) == normalized_target) {
            LOG_INFO("Resolved group name '" + group_name + "' to id " + group_info.group_id());
            return group_info.group_id();
        }
    }
    
    return "";
}

void GatewayService::sendErrorResponse(std::shared_ptr<ClientConnection> conn,
                                      const std::string& error_msg) {
    chat::common::Message error_msg_obj;
    error_msg_obj.setType(chat::common::MessageType::ERROR);
    error_msg_obj.setFrom("server");
    error_msg_obj.setTo(conn->getClientId());
    error_msg_obj.setContent("ERROR:" + error_msg);
    conn->sendMessage(error_msg_obj);
}

void GatewayService::startMessageSubscriber() {
    message_subscriber_thread_ = std::thread(&GatewayService::messageSubscriberLoop, this);
    LOG_INFO("Message subscriber thread started");
}

void GatewayService::stopMessageSubscriber() {
    if (message_subscriber_thread_.joinable()) {
        message_subscriber_thread_.join();
    }
    LOG_INFO("Message subscriber thread stopped");
}

void GatewayService::messageSubscriberLoop() {
    const std::string channel = "message_push_channel";
    
    // 订阅Redis channel
    if (!redis_client_->subscribe(channel)) {
        LOG_ERROR("Failed to subscribe to Redis channel: " + channel);
        return;
    }
    
    LOG_INFO("Message subscriber started, listening to channel: " + channel);
    
    while (running_) {
        try {
            std::string received_channel;
            std::string message_data;
            
            // 非阻塞方式获取消息（100ms超时）
            if (redis_client_->getMessage(received_channel, message_data, 100)) {
                if (received_channel == channel && !message_data.empty()) {
                    handleReceivedMessage(message_data);
                }
            }
            
            // 如果running_变为false，退出循环
            if (!running_) {
                break;
            }
        } catch (const std::exception& e) {
            LOG_ERROR("Error in message subscriber loop: " + std::string(e.what()));
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
    }
    
    // 取消订阅
    redis_client_->unsubscribe(channel);
    LOG_INFO("Message subscriber stopped");
}

void GatewayService::handleReceivedMessage(const std::string& message_data) {
    // 解析消息数据
    // 格式: message_id|from_user|to_user|group_id|content|timestamp|type
    std::istringstream iss(message_data);
    std::string token;
    std::vector<std::string> parts;
    
    while (std::getline(iss, token, '|')) {
        parts.push_back(token);
    }
    
    if (parts.size() < 7) {
        LOG_WARN("Invalid message format in subscriber: " + message_data);
        return;
    }
    
    std::string message_id = parts[0];
    std::string from_user = parts[1];
    std::string to_user = parts[2];
    std::string group_id = parts[3];
    std::string content = parts[4];
    int64_t timestamp = std::stoll(parts[5]);
    int type = std::stoi(parts[6]);
    
    // 确保from_user不为空，如果为空则记录警告
    if (from_user.empty()) {
        LOG_WARN("Received message with empty from_user: " + message_data);
        from_user = "unknown";
    }
    
    LOG_INFO("Gateway received message: " + message_id + " from " + from_user + " to " + (to_user.empty() ? group_id : to_user) + " type=" + std::to_string(type));
    
    // 构建Message对象，确保from字段正确设置
    chat::common::MessageType msg_type = static_cast<chat::common::MessageType>(type);
    chat::common::Message msg(msg_type, from_user, to_user.empty() ? group_id : to_user, content);
    msg.setTimestamp(timestamp);
    
    // 再次确保from字段正确（防御性编程）
    if (msg.getFrom() != from_user) {
        msg.setFrom(from_user);
        LOG_WARN("Fixed message from field: was '" + msg.getFrom() + "', now '" + from_user + "'");
    }
    
    // 根据消息类型推送给相应的客户端
    if (type == static_cast<int>(chat::common::MessageType::PRIVATE_MESSAGE)) {
        // 私聊消息：推送给目标用户
        // 注意：如果目标用户在线，消息可能已经通过直接推送收到，这里只处理离线消息和跨实例推送
        auto target_conn = conn_mgr_->getConnection(to_user);
        if (target_conn && target_conn->isConnected()) {
            // 用户在线，消息应该已经通过直接推送收到，跳过避免重复
            // 如果需要支持多实例部署，可以添加消息ID去重机制
            LOG_INFO("User " + to_user + " is online, message should have been pushed directly, skipping Redis channel push");
        } else {
            LOG_WARN("Target user " + to_user + " is not online, message will be stored for later delivery");
        }
    } else if (type == static_cast<int>(chat::common::MessageType::GROUP_MESSAGE)) {
        // 群组消息：推送给所有群成员（除了发送者）
        // 这里简化处理，实际应该从Group Service获取成员列表
        std::vector<std::string> exclude_ids = {from_user};
        conn_mgr_->broadcastMessage(msg, exclude_ids);
        LOG_INFO("Broadcasted group message to all connected clients (excluding " + from_user + ")");
    }
}

} // namespace gateway
} // namespace chat

