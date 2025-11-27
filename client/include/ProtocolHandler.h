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
    static chat::common::Message createLoginRequest(const std::string& username, const std::string& password);
    static chat::common::Message createRegisterRequest(const std::string& username, const std::string& password);
    static chat::common::Message createLogoutRequest();
    static chat::common::Message createPrivateMessage(const std::string& to_user, const std::string& content);
    static chat::common::Message createGroupMessage(const std::string& group_id, const std::string& content);
    static chat::common::Message createGroupCreateRequest(const std::string& group_name, const std::string& description);
    static chat::common::Message createGroupJoinRequest(const std::string& group_id);
    static chat::common::Message createGroupLeaveRequest(const std::string& group_id);
    static chat::common::Message createGroupListRequest();
    static chat::common::Message createGroupMembersRequest(const std::string& group_id);
    static chat::common::Message createUserListRequest();
    static chat::common::Message createHistoryRequest(const std::string& target_user,
                                                     const std::string& group_id,
                                                     int limit,
                                                     const std::string& group_name = "");
    static chat::common::Message createHeartbeat();
    
    // 解析响应消息
    static bool parseLoginResponse(const chat::common::Message& msg, bool& success, std::string& token, std::string& error);
    static bool parseRegisterResponse(const chat::common::Message& msg, bool& success, std::string& error);
    static bool parseMessageResponse(const chat::common::Message& msg, std::string& from, std::string& to, 
                                     std::string& content, int64_t& timestamp);
    
private:
    static std::string generateRequestId();
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_PROTOCOL_HANDLER_H

