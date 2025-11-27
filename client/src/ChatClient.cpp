#include "ChatClient.h"
#include "ProtocolHandler.h"
#include "Logger.h"
#include "Message.h"
#include <iostream>
#include <sstream>
#include <map>
#include <mutex>

namespace chat {
namespace client {

ChatClient::ChatClient()
    : running_(false)
    , logged_in_(false)
    , server_port_(0) {
}

ChatClient::~ChatClient() {
    cleanup();
}

bool ChatClient::initialize(const std::string& server_ip, int port) {
    server_ip_ = server_ip;
    server_port_ = port;
    
    // 创建组件
    socket_ = std::make_unique<ClientSocket>();
    ui_ = std::make_unique<ChatUI>();
    parser_ = std::make_unique<CommandParser>();
    executor_ = std::make_unique<CommandExecutor>(ui_.get(), 
        [this](const chat::common::Message& msg) { return this->sendMessage(msg); });
    
    // 设置登录/注册/登出/状态函数
    executor_->setLoginFunc([this](const std::string& username, const std::string& password) {
        return this->login(username, password);
    });
    executor_->setRegisterFunc([this](const std::string& username, const std::string& password) {
        return this->registerUser(username, password);
    });
    executor_->setLogoutFunc([this]() {
        this->logout();
    });
    executor_->setStatusFunc([this]() {
        return this->showStatus();
    });
    executor_->setGetUsernameFunc([this]() {
        return this->getUsername();
    });
    executor_->setIsLoggedInFunc([this]() {
        return this->isLoggedIn();
    });
    
    // 连接服务器
    if (!socket_->connect(server_ip, port)) {
        LOG_ERROR("Failed to connect to server");
        return false;
    }
    
    // 创建消息接收器
    receiver_ = std::make_unique<MessageReceiver>(socket_.get());
    setupCallbacks();
    receiver_->start();
    
    // 初始化UI
    ui_->initialize();
    
    running_ = true;
    LOG_INFO("Client initialized successfully");
    return true;
}

void ChatClient::cleanup() {
    stop();
    
    if (receiver_) {
        receiver_->stop();
    }
    
    if (socket_) {
        socket_->disconnect();
    }
}

bool ChatClient::login(const std::string& username, const std::string& password) {
    chat::common::Message login_msg = ProtocolHandler::createLoginRequest(username, password);
    
    if (!sendMessage(login_msg)) {
        return false;
    }
    
    // 等待响应（简化实现，实际应该异步处理）
    // TODO: 实现异步响应处理
    ui_->displayInfo("Login request sent, waiting for response...");
    
    return true;
}

bool ChatClient::registerUser(const std::string& username, const std::string& password) {
    chat::common::Message register_msg = ProtocolHandler::createRegisterRequest(username, password);
    
    if (!sendMessage(register_msg)) {
        return false;
    }
    
    ui_->displayInfo("Registration request sent, waiting for response...");
    
    return true;
}

void ChatClient::logout() {
    if (logged_in_) {
        // 发送登出请求，使用当前用户名
        chat::common::Message logout_msg = ProtocolHandler::createLogoutRequest();
        logout_msg.setFrom(username_);  // 设置用户名，服务端需要知道是谁在登出
        sendMessage(logout_msg);
        // 注意：不立即清除登录状态，等待服务端响应后再清除
    } else {
        ui_->displaySystemMessage("You are not logged in.");
    }
}

bool ChatClient::showStatus() {
    std::ostringstream oss;
    oss << "\n=== Connection Status ===" << std::endl;
    oss << "Server: " << server_ip_ << ":" << server_port_ << std::endl;
    oss << "Connected: " << (socket_->isConnected() ? "Yes" : "No") << std::endl;
    oss << "Logged in: " << (logged_in_ ? "Yes" : "No") << std::endl;
    if (logged_in_) {
        oss << "Username: " << username_ << std::endl;
        oss << "Token: " << (token_.empty() ? "N/A" : token_.substr(0, 20) + "...") << std::endl;
    }
    oss << "========================\n" << std::endl;
    ui_->displaySystemMessage(oss.str());
    return true;
}

void ChatClient::run() {
    if (!running_) {
        return;
    }
    
    ui_->displaySystemMessage("Welcome to cchat Client!");
    ui_->displaySystemMessage("Type /help for available commands");
    ui_->displaySystemMessage("Please login: /login <username> <password>");
    
    // 主循环
    while (running_) {
        std::string input = ui_->getUserInput();
        
        if (input.empty()) {
            continue;
        }
        
        processUserInput(input);
    }
}

void ChatClient::stop() {
    running_ = false;
}

void ChatClient::setupCallbacks() {
    receiver_->setMessageCallback([this](const chat::common::Message& msg) {
        this->handleReceivedMessage(msg);
    });
    
    receiver_->setErrorCallback([this](const std::string& error) {
        this->handleError(error);
    });
}

void ChatClient::handleReceivedMessage(const chat::common::Message& msg) {
    chat::common::MessageType type = msg.getType();
    
    switch (type) {
        case chat::common::MessageType::LOGIN_RESPONSE: {
            bool success;
            std::string token, error;
            if (ProtocolHandler::parseLoginResponse(msg, success, token, error)) {
                if (success) {
                    logged_in_ = true;
                    token_ = token;
                    // 从to字段获取用户名（服务端在登录响应中将用户名放在to字段）
                    username_ = msg.getTo().empty() ? msg.getFrom() : msg.getTo();
                    ui_->setUsername(username_);
                    ui_->setStatus("Logged in");
                    ui_->displaySystemMessage("Login successful!");
                } else {
                    ui_->displayError("Login failed: " + error);
                }
            }
            break;
        }
        
        case chat::common::MessageType::REGISTER_RESPONSE: {
            bool success;
            std::string error;
            if (ProtocolHandler::parseRegisterResponse(msg, success, error)) {
                if (success) {
                    ui_->displaySystemMessage("Registration successful! Please login.");
                } else {
                    ui_->displayError("Registration failed: " + error);
                }
            }
            break;
        }
        
        case chat::common::MessageType::PRIVATE_MESSAGE:
        case chat::common::MessageType::GROUP_MESSAGE: {
            ui_->displayMessage(msg);
            break;
        }
        
        case chat::common::MessageType::MESSAGE_ACK: {
            // 消息确认 - 静默处理，或者可以显示一个简单的确认信息
            // content 包含 message_id
            // 这里可以选择静默处理，或者显示确认信息
            // ui_->displaySystemMessage("Message sent successfully (ID: " + msg.getContent() + ")");
            break;
        }
        
        case chat::common::MessageType::SYSTEM_NOTIFICATION: {
            ui_->displaySystemMessage(msg.getContent());
            // 检查是否是强制登出通知
            std::string content = msg.getContent();
            if (content.find("logged in from another device") != std::string::npos ||
                content.find("been logged out") != std::string::npos) {
                // 清除登录状态
                logged_in_ = false;
                token_.clear();
                username_.clear();
                ui_->setUsername("");
                ui_->setStatus("Not logged in");
                LOG_INFO("Logged out due to login from another device");
            }
            break;
        }
        
        case chat::common::MessageType::ERROR: {
            ui_->displayError(msg.getContent());
            break;
        }
        
        case chat::common::MessageType::USER_LIST_RESPONSE: {
            // 用户列表响应 - 解析格式: success|user1,user2,user3,...
            std::string content = msg.getContent();
            size_t pos = content.find('|');
            if (pos != std::string::npos) {
                std::string status = content.substr(0, pos);
                std::string data = content.substr(pos + 1);
                if (status == "success") {
                    if (data.empty()) {
                        ui_->displaySystemMessage("No users online.");
                    } else {
                        ui_->displaySystemMessage("Online users:");
                        std::istringstream iss(data);
                        std::string user;
                        int count = 0;
                        while (std::getline(iss, user, ',')) {
                            ui_->displaySystemMessage("  - " + user);
                            count++;
                        }
                        ui_->displaySystemMessage("Total: " + std::to_string(count) + " user(s)");
                    }
                } else {
                    ui_->displayError("Failed to get user list: " + data);
                }
            } else {
                ui_->displaySystemMessage("User list: " + content);
            }
            break;
        }
        
        case chat::common::MessageType::GROUP_CREATE_RESPONSE: {
            // 群组创建响应 - 解析格式: success|group_id 或 error|error_msg
            std::string content = msg.getContent();
            size_t pos = content.find('|');
            if (pos != std::string::npos) {
                std::string status = content.substr(0, pos);
                std::string data = content.substr(pos + 1);
                if (status == "success") {
                    ui_->displaySystemMessage("Group created successfully! Group ID: " + data);
                } else {
                    ui_->displayError("Failed to create group: " + data);
                }
            } else {
                ui_->displaySystemMessage("Group creation: " + content);
            }
            break;
        }
        
        case chat::common::MessageType::GROUP_JOIN_RESPONSE: {
            // 加入群组响应 - 解析格式: success 或 error|error_msg
            std::string content = msg.getContent();
            size_t pos = content.find('|');
            if (pos != std::string::npos) {
                std::string status = content.substr(0, pos);
                std::string data = content.substr(pos + 1);
                if (status == "success") {
                    ui_->displaySystemMessage("Successfully joined the group!");
                } else {
                    ui_->displayError("Failed to join group: " + data);
                }
            } else if (content == "success") {
                ui_->displaySystemMessage("Successfully joined the group!");
            } else {
                ui_->displaySystemMessage("Join group: " + content);
            }
            break;
        }
        
        case chat::common::MessageType::GROUP_LEAVE_RESPONSE: {
            // 离开群组响应 - 解析格式: success 或 error|error_msg
            std::string content = msg.getContent();
            size_t pos = content.find('|');
            if (pos != std::string::npos) {
                std::string status = content.substr(0, pos);
                std::string data = content.substr(pos + 1);
                if (status == "success") {
                    ui_->displaySystemMessage("Successfully left the group!");
                } else {
                    ui_->displayError("Failed to leave group: " + data);
                }
            } else if (content == "success") {
                ui_->displaySystemMessage("Successfully left the group!");
            } else {
                ui_->displaySystemMessage("Leave group: " + content);
            }
            break;
        }
        
        case chat::common::MessageType::GROUP_LIST_RESPONSE: {
            // 群组列表响应 - 解析格式: success|group_id1|group_name1,group_id2|group_name2,...
            std::string content = msg.getContent();
            size_t pos = content.find('|');
            if (pos != std::string::npos) {
                std::string status = content.substr(0, pos);
                std::string data = content.substr(pos + 1);
                if (status == "success") {
                    if (data.empty()) {
                        ui_->displaySystemMessage("You are not in any groups.");
                    } else {
                        ui_->displaySystemMessage("Your groups:");
                        std::istringstream iss(data);
                        std::string group;
                        while (std::getline(iss, group, ',')) {
                            size_t sep = group.find('|');
                            if (sep != std::string::npos) {
                                std::string group_id = group.substr(0, sep);
                                std::string group_name = group.substr(sep + 1);
                                ui_->displaySystemMessage("  - " + group_name + " (ID: " + group_id + ")");
                            } else {
                                ui_->displaySystemMessage("  - " + group);
                            }
                        }
                    }
                } else {
                    ui_->displayError("Failed to get group list: " + data);
                }
            } else {
                ui_->displaySystemMessage("Group list: " + content);
            }
            break;
        }
        
        case chat::common::MessageType::HISTORY_RESPONSE: {
            // 历史消息响应 - 解析格式: success|message1|||message2|||...
            // 每个消息格式: "from|to|group_id|content|timestamp|type"
            std::string content = msg.getContent();
            size_t pos = content.find('|');
            if (pos != std::string::npos) {
                std::string status = content.substr(0, pos);
                std::string data = content.substr(pos + 1);
                if (status == "success") {
                    if (data.empty()) {
                        ui_->displaySystemMessage("No message history.");
                    } else {
                        ui_->displaySystemMessage("=== Message History ===");
                        // 使用换行符分隔多个消息
                        std::istringstream iss(data);
                        std::string message_str;
                        int count = 0;
                        int parse_errors = 0;
                        while (std::getline(iss, message_str)) {
                            if (message_str.empty()) continue;
                            
                            // 解析单个消息: from|to|group_id|content|timestamp|type
                            std::vector<std::string> parts;
                            std::istringstream msg_iss(message_str);
                            std::string part;
                            while (std::getline(msg_iss, part, '|')) {
                                parts.push_back(part);
                            }
                            
                            if (parts.size() >= 6) {
                                try {
                                    std::string from = parts[0];
                                    std::string to = parts[1];
                                    std::string group_id = parts[2];
                                    std::string msg_content = parts[3];
                                    int64_t timestamp = std::stoll(parts[4]);
                                    int type = std::stoi(parts[5]);
                                    
                                    // 格式化时间戳
                                    time_t ts = timestamp;
                                    struct tm* timeinfo = localtime(&ts);
                                    char time_str[64];
                                    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", timeinfo);
                                    
                                    // 显示消息
                                    if (type == static_cast<int>(chat::common::MessageType::PRIVATE_MESSAGE)) {
                                        ui_->displaySystemMessage("[" + std::string(time_str) + "] " + from + " -> " + to + ": " + msg_content);
                                    } else if (type == static_cast<int>(chat::common::MessageType::GROUP_MESSAGE)) {
                                        // 对于群组消息，显示群组名称或ID，以及发送者
                                        ui_->displaySystemMessage("[" + std::string(time_str) + "] " + from + " @ " + group_id + ": " + msg_content);
                                    } else {
                                        // 未知类型，也显示出来
                                        ui_->displaySystemMessage("[" + std::string(time_str) + "] " + from + ": " + msg_content);
                                    }
                                    count++;
                                } catch (const std::exception& e) {
                                    parse_errors++;
                                    ui_->displayError("Failed to parse message: " + std::string(e.what()) + ", raw: " + message_str);
                                }
                            } else {
                                // 解析失败，显示原始数据用于调试
                                parse_errors++;
                                ui_->displayError("Invalid message format (parts: " + std::to_string(parts.size()) + ", expected 6): " + message_str);
                            }
                        }
                        if (count > 0) {
                            ui_->displaySystemMessage("=== Total: " + std::to_string(count) + " message(s) ===");
                        } else if (parse_errors > 0) {
                            ui_->displayError("Failed to parse " + std::to_string(parse_errors) + " message(s).");
                        } else {
                            ui_->displaySystemMessage("No messages found in history.");
                        }
                    }
                } else {
                    ui_->displayError("Failed to get message history: " + data);
                }
            } else {
                ui_->displaySystemMessage("History: " + content);
            }
            break;
        }
        
        case chat::common::MessageType::LOGOUT_RESPONSE: {
            // 登出响应 - 清除登录状态，但保持连接，允许重新登录
            logged_in_ = false;
            token_.clear();
            username_.clear();
            ui_->setUsername("");
            ui_->setStatus("Not logged in");
            ui_->displaySystemMessage("Logged out successfully. You can login again with /login <username> <password>");
            break;
        }
        
        default:
            LOG_INFO("Received unhandled message type: " + std::to_string(static_cast<int>(type)));
            break;
    }
}

void ChatClient::handleError(const std::string& error) {
    ui_->displayError(error);
    if (!socket_->isConnected()) {
        ui_->displayError("Connection lost. Please reconnect or use /quit to exit.");
        // TODO: 实现重连逻辑
    }
}

void ChatClient::processUserInput(const std::string& input) {
    if (parser_->isCommand(input)) {
        ParsedCommand cmd = parser_->parse(input);
        
        if (cmd.type == CommandType::QUIT) {
            logout();
            stop();
            return;
        }
        
        if (!executor_->execute(cmd)) {
            // 命令执行返回false，可能需要退出
            stop();
        }
    } else {
        // 普通消息输入（如果已登录）
        if (logged_in_) {
            ui_->displayInfo("Type /msg <username> <message> to send a message");
        } else {
            ui_->displayError("Please login first. Use /login <username> <password>");
        }
    }
}

bool ChatClient::sendMessage(const chat::common::Message& msg) {
    if (!socket_->isConnected()) {
        ui_->displayError("Not connected to server");
        return false;
    }
    
    return socket_->sendMessage(msg);
}

} // namespace client
} // namespace chat

