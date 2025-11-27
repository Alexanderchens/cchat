#include "ProtocolHandler.h"
#include "Logger.h"
#include <sstream>
#include <random>
#include <ctime>

namespace chat {
namespace client {

chat::common::Message ProtocolHandler::createLoginRequest(const std::string& username, const std::string& password) {
    chat::common::Message msg(chat::common::MessageType::LOGIN_REQUEST, username, "", password);
    return msg;
}

chat::common::Message ProtocolHandler::createRegisterRequest(const std::string& username, const std::string& password) {
    chat::common::Message msg(chat::common::MessageType::REGISTER_REQUEST, username, "", password);
    return msg;
}

chat::common::Message ProtocolHandler::createLogoutRequest() {
    chat::common::Message msg(chat::common::MessageType::LOGOUT_REQUEST, "", "", "");
    return msg;
}

chat::common::Message ProtocolHandler::createPrivateMessage(const std::string& to_user, const std::string& content) {
    chat::common::Message msg(chat::common::MessageType::PRIVATE_MESSAGE, "", to_user, content);
    msg.setTimestamp(time(nullptr));
    return msg;
}

chat::common::Message ProtocolHandler::createGroupMessage(const std::string& group_id, const std::string& content) {
    chat::common::Message msg(chat::common::MessageType::GROUP_MESSAGE, "", group_id, content);
    msg.setTimestamp(time(nullptr));
    return msg;
}

chat::common::Message ProtocolHandler::createGroupCreateRequest(const std::string& group_name, const std::string& description) {
    std::string content = group_name + "|" + description;
    chat::common::Message msg(chat::common::MessageType::GROUP_CREATE_REQUEST, "", "", content);
    return msg;
}

chat::common::Message ProtocolHandler::createGroupJoinRequest(const std::string& group_id) {
    chat::common::Message msg(chat::common::MessageType::GROUP_JOIN_REQUEST, "", group_id, "");
    return msg;
}

chat::common::Message ProtocolHandler::createGroupLeaveRequest(const std::string& group_id) {
    chat::common::Message msg(chat::common::MessageType::GROUP_LEAVE_REQUEST, "", group_id, "");
    return msg;
}

chat::common::Message ProtocolHandler::createGroupListRequest() {
    chat::common::Message msg(chat::common::MessageType::GROUP_LIST_REQUEST, "", "", "");
    return msg;
}

chat::common::Message ProtocolHandler::createGroupMembersRequest(const std::string& group_id) {
    chat::common::Message msg(chat::common::MessageType::GROUP_MEMBERS_REQUEST, "", group_id, "");
    return msg;
}

chat::common::Message ProtocolHandler::createUserListRequest() {
    chat::common::Message msg(chat::common::MessageType::USER_LIST_REQUEST, "", "", "");
    return msg;
}

chat::common::Message ProtocolHandler::createHistoryRequest(const std::string& target_user,
                                                            const std::string& group_id,
                                                            int limit,
                                                            const std::string& group_name) {
    // content格式: "target_user|group_id|limit|group_name"
    std::ostringstream oss;
    oss << target_user << "|" << group_id << "|" << limit << "|" << group_name;
    chat::common::Message msg(chat::common::MessageType::HISTORY_REQUEST, "", "", oss.str());
    return msg;
}

chat::common::Message ProtocolHandler::createHeartbeat() {
    chat::common::Message msg(chat::common::MessageType::HEARTBEAT, "", "", "");
    return msg;
}

bool ProtocolHandler::parseLoginResponse(const chat::common::Message& msg, bool& success, std::string& token, std::string& error) {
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

bool ProtocolHandler::parseRegisterResponse(const chat::common::Message& msg, bool& success, std::string& error) {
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

bool ProtocolHandler::parseMessageResponse(const chat::common::Message& msg, std::string& from, std::string& to,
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

