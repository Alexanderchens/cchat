#ifndef CHAT_COMMON_MESSAGE_H
#define CHAT_COMMON_MESSAGE_H

#include <string>
#include <cstdint>

namespace chat {
namespace common {

enum class MessageType : uint32_t {
    LOGIN_REQUEST = 0x0101,
    LOGIN_RESPONSE = 0x0102,
    REGISTER_REQUEST = 0x0103,
    REGISTER_RESPONSE = 0x0104,
    LOGOUT_REQUEST = 0x0105,
    LOGOUT_RESPONSE = 0x0106,
    PRIVATE_MESSAGE = 0x0201,
    GROUP_MESSAGE = 0x0202,
    MESSAGE_ACK = 0x0203,
    GROUP_CREATE_REQUEST = 0x0301,
    GROUP_CREATE_RESPONSE = 0x0302,
    GROUP_JOIN_REQUEST = 0x0303,
    GROUP_JOIN_RESPONSE = 0x0304,
    GROUP_LEAVE_REQUEST = 0x0305,
    GROUP_LEAVE_RESPONSE = 0x0306,
    GROUP_LIST_REQUEST = 0x0307,
    GROUP_LIST_RESPONSE = 0x0308,
    GROUP_MEMBERS_REQUEST = 0x0309,
    GROUP_MEMBERS_RESPONSE = 0x030A,
    USER_LIST_REQUEST = 0x0401,
    USER_LIST_RESPONSE = 0x0402,
    HISTORY_REQUEST = 0x0403,
    HISTORY_RESPONSE = 0x0404,
    HEARTBEAT = 0x0501,
    ERROR = 0x05FF,
    SYSTEM_NOTIFICATION = 0x0502
};

class Message {
public:
    Message();
    Message(MessageType type, const std::string& from, const std::string& to, 
            const std::string& content);
    
    MessageType getType() const { return type_; }
    std::string getFrom() const { return from_; }
    std::string getTo() const { return to_; }
    std::string getContent() const { return content_; }
    std::string getMessageId() const { return message_id_; }
    int64_t getTimestamp() const { return timestamp_; }
    
    void setType(MessageType type) { type_ = type; }
    void setFrom(const std::string& from) { from_ = from; }
    void setTo(const std::string& to) { to_ = to; }
    void setContent(const std::string& content) { content_ = content; }
    void setTimestamp(int64_t timestamp) { timestamp_ = timestamp; }
    
    // 序列化/反序列化
    std::string serialize() const;
    static Message deserialize(const std::string& data);
    static Message deserialize(const char* data, size_t len);
    
private:
    MessageType type_;
    std::string message_id_;
    std::string from_;
    std::string to_;
    std::string content_;
    int64_t timestamp_;
    
    std::string generateMessageId();
};

} // namespace common
} // namespace chat

#endif // CHAT_COMMON_MESSAGE_H

