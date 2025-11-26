#ifndef CHAT_CLIENT_PROTOCOL_HANDLER_H
#define CHAT_CLIENT_PROTOCOL_HANDLER_H

#include "Message.h"
#include <string>

namespace chat {
namespace client {

class ProtocolHandler {
public:
    ProtocolHandler();
    ~ProtocolHandler();
    
    // 创建各种请求消息
    static Message createLoginRequest(const std::string& username, const std::string& password);
    static Message createRegisterRequest(const std::string& username, const std::string& password);
    static Message createLogoutRequest();
    static Message createPrivateMessage(const std::string& to_user, const std::string& content);
    static Message createGroupMessage(const std::string& group_id, const std::string& content);
    static Message createGroupCreateRequest(const std::string& group_name, const std::string& description);
    static Message createGroupJoinRequest(const std::string& group_id);
    static Message createGroupLeaveRequest(const std::string& group_id);
    static Message createGroupListRequest();
    static Message createUserListRequest();
    static Message createHeartbeat();
    
    // 解析响应消息
    static bool parseLoginResponse(const Message& msg, bool& success, std::string& token, std::string& error);
    static bool parseRegisterResponse(const Message& msg, bool& success, std::string& error);
    static bool parseMessageResponse(const Message& msg, std::string& from, std::string& to, 
                                     std::string& content, int64_t& timestamp);
    
private:
    static std::string generateRequestId();
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_PROTOCOL_HANDLER_H

