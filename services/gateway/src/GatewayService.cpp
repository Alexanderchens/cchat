#include "GatewayService.h"
#include "ServerSocket.h"
#include "ClientConnection.h"
#include "ConnectionManager.h"
#include "GrpcClientManager.h"
#include "ConsulClient.h"
#include "Logger.h"
#include "Message.h"
#include "auth.grpc.pb.h"
#include "message.grpc.pb.h"
#include <grpcpp/grpcpp.h>
#include <stdexcept>
#include <sstream>
#include <vector>
#include <algorithm>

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
        conn_mgr_ = std::make_unique<ConnectionManager>();
        grpc_client_mgr_ = std::make_unique<GrpcClientManager>();
        consul_client_ = std::make_unique<ConsulClient>("localhost", 8500);
        
        // 启动TCP服务器
        if (!server_socket_->start()) {
            LOG_ERROR("Failed to start TCP server");
            return false;
        }
        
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
    // TODO: 实现Consul注册
    LOG_INFO("Registering to Consul...");
    // consul_client_->registerService("gateway-service", "gateway-1", "localhost", tcp_port_);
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
    std::vector<std::string> parts;
    std::istringstream iss(msg.getContent());
    std::string part;
    while (std::getline(iss, part, ':')) {
        parts.push_back(part);
    }
    
    if (parts.size() < 2) {
        sendErrorResponse(conn, "Invalid login request format");
        return;
    }
    
    std::string username = parts[0];
    std::string password = parts[1];
    
    // 调用Auth Service
    auto auth_client = grpc_client_mgr_->getAuthClient();
    if (!auth_client) {
        sendErrorResponse(conn, "Auth service unavailable");
        return;
    }
    
    chat::auth::LoginRequest request;
    request.set_username(username);
    request.set_password(password);
    request.set_client_id(conn->getClientId());
    
    chat::auth::LoginResponse response;
    grpc::ClientContext context;
    grpc::Status status = auth_client->Login(&context, request, &response);
    
    // 发送响应
    chat::common::Message reply;
    if (status.ok() && response.success()) {
        reply.setType(chat::common::MessageType::LOGIN_RESPONSE);
        reply.setFrom("server");
        reply.setTo(username);
        reply.setContent("SUCCESS");
        
        // 保存用户映射
        conn->setClientId(username);
        conn_mgr_->addConnection(conn);
    } else {
        reply.setType(chat::common::MessageType::LOGIN_RESPONSE);
        reply.setFrom("server");
        reply.setTo(username);
        reply.setContent("FAILED:" + response.message());
    }
    
    conn->sendMessage(reply);
}

void GatewayService::handleRegisterRequest(const chat::common::Message& msg,
                                          std::shared_ptr<ClientConnection> conn) {
    // 解析注册请求
    std::vector<std::string> parts;
    std::istringstream iss(msg.getContent());
    std::string part;
    while (std::getline(iss, part, ':')) {
        parts.push_back(part);
    }
    
    if (parts.size() < 2) {
        sendErrorResponse(conn, "Invalid register request format");
        return;
    }
    
    std::string username = parts[0];
    std::string password = parts[1];
    
    // 调用Auth Service
    auto auth_client = grpc_client_mgr_->getAuthClient();
    if (!auth_client) {
        sendErrorResponse(conn, "Auth service unavailable");
        return;
    }
    
    chat::auth::RegisterRequest request;
    request.set_username(username);
    request.set_password(password);
    
    chat::auth::RegisterResponse response;
    grpc::ClientContext context;
    grpc::Status status = auth_client->Register(&context, request, &response);
    
    // 发送响应
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::REGISTER_RESPONSE);
    reply.setFrom("server");
    reply.setTo(username);
    
    if (status.ok() && response.success()) {
        reply.setContent("SUCCESS");
    } else {
        reply.setContent("FAILED:" + response.message());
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
        request.set_token(""); // TODO: 从连接中获取token
        
        chat::auth::LogoutResponse response;
        grpc::ClientContext context;
        auth_client->Logout(&context, request, &response);
    }
    
    // 发送响应
    chat::common::Message reply;
    reply.setType(chat::common::MessageType::LOGOUT_RESPONSE);
    reply.setFrom("server");
    reply.setTo(username);
    reply.setContent("SUCCESS");
    
    conn->sendMessage(reply);
    
    // 关闭连接
    conn->close();
    conn_mgr_->removeConnection(username);
}

void GatewayService::handlePrivateMessage(const chat::common::Message& msg,
                                         std::shared_ptr<ClientConnection> conn) {
    // 调用Message Service
    auto msg_client = grpc_client_mgr_->getMessageClient();
    if (!msg_client) {
        sendErrorResponse(conn, "Message service unavailable");
        return;
    }
    
    chat::message::SendMessageRequest request;
    request.set_from_user(msg.getFrom());
    request.set_to_user(msg.getTo());
    request.set_content(msg.getContent());
    request.set_type(chat::message::MessageType::PRIVATE_MESSAGE);
    request.set_timestamp(msg.getTimestamp());
    
    chat::message::SendMessageResponse response;
    grpc::ClientContext context;
    grpc::Status status = msg_client->SendMessage(&context, request, &response);
    
    if (status.ok() && response.success()) {
        // 查找目标用户连接并推送消息
        auto target_conn = conn_mgr_->getConnection(msg.getTo());
        if (target_conn && target_conn->isConnected()) {
            target_conn->sendMessage(msg);
        }
        
        // 发送ACK
        chat::common::Message ack;
        ack.setType(chat::common::MessageType::MESSAGE_ACK);
        ack.setFrom("server");
        ack.setTo(msg.getFrom());
        ack.setContent(response.message_id());
        conn->sendMessage(ack);
    } else {
        sendErrorResponse(conn, "Failed to send message");
    }
}

void GatewayService::handleGroupMessage(const chat::common::Message& msg,
                                       std::shared_ptr<ClientConnection> conn) {
    // 调用Message Service
    auto msg_client = grpc_client_mgr_->getMessageClient();
    if (!msg_client) {
        sendErrorResponse(conn, "Message service unavailable");
        return;
    }
    
    chat::message::SendMessageRequest request;
    request.set_from_user(msg.getFrom());
    request.set_group_id(msg.getTo()); // 群组ID在to字段
    request.set_content(msg.getContent());
    request.set_type(chat::message::MessageType::GROUP_MESSAGE);
    request.set_timestamp(msg.getTimestamp());
    
    chat::message::SendMessageResponse response;
    grpc::ClientContext context;
    grpc::Status status = msg_client->SendMessage(&context, request, &response);
    
    if (status.ok() && response.success()) {
        // TODO: 获取群组成员列表并推送消息
        // 这里需要调用Group Service获取成员列表
        
        // 发送ACK
        chat::common::Message ack;
        ack.setType(chat::common::MessageType::MESSAGE_ACK);
        ack.setFrom("server");
        ack.setTo(msg.getFrom());
        ack.setContent(response.message_id());
        conn->sendMessage(ack);
    } else {
        sendErrorResponse(conn, "Failed to send group message");
    }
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

} // namespace gateway
} // namespace chat

