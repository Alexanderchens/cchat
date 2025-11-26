#include "ProtocolHandler.h"
#include "../common/include/Logger.h"
#include <sstream>
#include <random>
#include <ctime>

namespace chat {
namespace client {

Message ProtocolHandler::createLoginRequest(const std::string& username, const std::string& password) {
    Message msg(chat::common::MessageType::LOGIN_REQUEST, username, "", password);
    return msg;
}

Message ProtocolHandler::createRegisterRequest(const std::string& username, const std::string& password) {
    Message msg(chat::common::MessageType::REGISTER_REQUEST, username, "", password);
    return msg;
}

Message ProtocolHandler::createLogoutRequest() {
    Message msg(chat::common::MessageType::LOGOUT_REQUEST, "", "", "");
    return msg;
}

Message ProtocolHandler::createPrivateMessage(const std::string& to_user, const std::string& content) {
    Message msg(chat::common::MessageType::PRIVATE_MESSAGE, "", to_user, content);
    msg.setTimestamp(time(nullptr));
    return msg;
}

Message ProtocolHandler::createGroupMessage(const std::string& group_id, const std::string& content) {
    Message msg(chat::common::MessageType::GROUP_MESSAGE, "", group_id, content);
    msg.setTimestamp(time(nullptr));
    return msg;
}

Message ProtocolHandler::createGroupCreateRequest(const std::string& group_name, const std::string& description) {
    std::string content = group_name + "|" + description;
    Message msg(chat::common::MessageType::GROUP_CREATE_REQUEST, "", "", content);
    return msg;
}

Message ProtocolHandler::createGroupJoinRequest(const std::string& group_id) {
    Message msg(chat::common::MessageType::GROUP_JOIN_REQUEST, "", group_id, "");
    return msg;
}

Message ProtocolHandler::createGroupLeaveRequest(const std::string& group_id) {
    Message msg(chat::common::MessageType::GROUP_LEAVE_REQUEST, "", group_id, "");
    return msg;
}

Message ProtocolHandler::createGroupListRequest() {
    Message msg(chat::common::MessageType::GROUP_LIST_REQUEST, "", "", "");
    return msg;
}

Message ProtocolHandler::createUserListRequest() {
    Message msg(chat::common::MessageType::USER_LIST_REQUEST, "", "", "");
    return msg;
}

Message ProtocolHandler::createHeartbeat() {
    Message msg(chat::common::MessageType::HEARTBEAT, "", "", "");
    return msg;
}

bool ProtocolHandler::parseLoginResponse(const Message& msg, bool& success, std::string& token, std::string& error) {
    if (msg.getType() != chat::common::MessageType::LOGIN_RESPONSE) {
        return false;
    }
    
    // 解析响应内容: "success|token" 或 "error|error_message"
    std::string content = msg.getContent();
    size_t pos = content.find('|');
    
    if (pos == std::string::npos) {
        return false;
    }
    
    std::string status = content.substr(0, pos);
    std::string data = content.substr(pos + 1);
    
    if (status == "success") {
        success = true;
        token = data;
        error = "";
    } else {
        success = false;
        token = "";
        error = data;
    }
    
    return true;
}

bool ProtocolHandler::parseRegisterResponse(const Message& msg, bool& success, std::string& error) {
    if (msg.getType() != chat::common::MessageType::REGISTER_RESPONSE) {
        return false;
    }
    
    std::string content = msg.getContent();
    size_t pos = content.find('|');
    
    if (pos == std::string::npos) {
        return false;
    }
    
    std::string status = content.substr(0, pos);
    std::string data = content.substr(pos + 1);
    
    if (status == "success") {
        success = true;
        error = "";
    } else {
        success = false;
        error = data;
    }
    
    return true;
}

bool ProtocolHandler::parseMessageResponse(const Message& msg, std::string& from, std::string& to,
                                           std::string& content, int64_t& timestamp) {
    if (msg.getType() != chat::common::MessageType::PRIVATE_MESSAGE &&
        msg.getType() != chat::common::MessageType::GROUP_MESSAGE) {
        return false;
    }
    
    from = msg.getFrom();
    to = msg.getTo();
    content = msg.getContent();
    timestamp = msg.getTimestamp();
    
    return true;
}

std::string ProtocolHandler::generateRequestId() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    std::ostringstream oss;
    oss << std::hex;
    for (int i = 0; i < 16; ++i) {
        oss << dis(gen);
    }
    return oss.str();
}

} // namespace client
} // namespace chat

