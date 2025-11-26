#include "ChatClient.h"
#include "ProtocolHandler.h"
#include "../common/include/Logger.h"
#include "../common/include/Message.h"
#include <iostream>
#include <sstream>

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
        [this](const Message& msg) { return this->sendMessage(msg); });
    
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
    Message login_msg = ProtocolHandler::createLoginRequest(username, password);
    
    if (!sendMessage(login_msg)) {
        return false;
    }
    
    // 等待响应（简化实现，实际应该异步处理）
    // TODO: 实现异步响应处理
    ui_->displayInfo("Login request sent, waiting for response...");
    
    return true;
}

bool ChatClient::registerUser(const std::string& username, const std::string& password) {
    Message register_msg = ProtocolHandler::createRegisterRequest(username, password);
    
    if (!sendMessage(register_msg)) {
        return false;
    }
    
    ui_->displayInfo("Registration request sent, waiting for response...");
    
    return true;
}

void ChatClient::logout() {
    if (logged_in_) {
        Message logout_msg = ProtocolHandler::createLogoutRequest();
        sendMessage(logout_msg);
        logged_in_ = false;
        token_.clear();
        username_.clear();
    }
}

void ChatClient::run() {
    if (!running_) {
        return;
    }
    
    ui_->displaySystemMessage("Welcome to C++ Chat Client!");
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
    receiver_->setMessageCallback([this](const Message& msg) {
        this->handleReceivedMessage(msg);
    });
    
    receiver_->setErrorCallback([this](const std::string& error) {
        this->handleError(error);
    });
}

void ChatClient::handleReceivedMessage(const Message& msg) {
    chat::common::MessageType type = msg.getType();
    
    switch (type) {
        case chat::common::MessageType::LOGIN_RESPONSE: {
            bool success;
            std::string token, error;
            if (ProtocolHandler::parseLoginResponse(msg, success, token, error)) {
                if (success) {
                    logged_in_ = true;
                    token_ = token;
                    username_ = msg.getFrom();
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
        
        case chat::common::MessageType::SYSTEM_NOTIFICATION: {
            ui_->displaySystemMessage(msg.getContent());
            break;
        }
        
        case chat::common::MessageType::ERROR: {
            ui_->displayError(msg.getContent());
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
        ui_->displayError("Connection lost. Attempting to reconnect...");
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

bool ChatClient::sendMessage(const Message& msg) {
    if (!socket_->isConnected()) {
        ui_->displayError("Not connected to server");
        return false;
    }
    
    return socket_->sendMessage(msg);
}

} // namespace client
} // namespace chat

