#include "Message.h"
#include <sstream>
#include <iomanip>
#include <random>
#include <ctime>
#include <cstring>

namespace chat {
namespace common {

Message::Message() 
    : type_(MessageType::ERROR)
    , timestamp_(time(nullptr)) {
    message_id_ = generateMessageId();
}

Message::Message(MessageType type, const std::string& from, 
                 const std::string& to, const std::string& content)
    : type_(type)
    , from_(from)
    , to_(to)
    , content_(content)
    , timestamp_(time(nullptr)) {
    message_id_ = generateMessageId();
}

std::string Message::generateMessageId() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    std::ostringstream oss;
    oss << std::hex;
    for (int i = 0; i < 32; ++i) {
        oss << dis(gen);
    }
    return oss.str();
}

std::string Message::serialize() const {
    std::ostringstream oss;
    
    // 消息头：24字节
    uint32_t type = static_cast<uint32_t>(type_);
    uint32_t from_len = from_.length();
    uint32_t to_len = to_.length();
    uint32_t content_len = content_.length();
    
    oss.write(reinterpret_cast<const char*>(&type), sizeof(type));
    oss.write(reinterpret_cast<const char*>(&from_len), sizeof(from_len));
    oss.write(reinterpret_cast<const char*>(&to_len), sizeof(to_len));
    oss.write(reinterpret_cast<const char*>(&content_len), sizeof(content_len));
    oss.write(reinterpret_cast<const char*>(&timestamp_), sizeof(timestamp_));
    
    // 消息体
    oss.write(from_.c_str(), from_len);
    oss.write(to_.c_str(), to_len);
    oss.write(content_.c_str(), content_len);
    
    return oss.str();
}

Message Message::deserialize(const std::string& data) {
    return deserialize(data.data(), data.length());
}

Message Message::deserialize(const char* data, size_t len) {
    if (len < 24) {
        throw std::runtime_error("Invalid message: too short");
    }
    
    const char* ptr = data;
    
    // 读取消息头
    uint32_t type = *reinterpret_cast<const uint32_t*>(ptr);
    ptr += 4;
    
    uint32_t from_len = *reinterpret_cast<const uint32_t*>(ptr);
    ptr += 4;
    
    uint32_t to_len = *reinterpret_cast<const uint32_t*>(ptr);
    ptr += 4;
    
    uint32_t content_len = *reinterpret_cast<const uint32_t*>(ptr);
    ptr += 4;
    
    int64_t timestamp = *reinterpret_cast<const int64_t*>(ptr);
    ptr += 8;
    
    // 验证长度
    if (len < 24 + from_len + to_len + content_len) {
        throw std::runtime_error("Invalid message: length mismatch");
    }
    
    // 读取消息体
    std::string from(ptr, from_len);
    ptr += from_len;
    
    std::string to(ptr, to_len);
    ptr += to_len;
    
    std::string content(ptr, content_len);
    
    Message msg;
    msg.setType(static_cast<MessageType>(type));
    msg.setFrom(from);
    msg.setTo(to);
    msg.setContent(content);
    msg.setTimestamp(timestamp);
    
    return msg;
}

} // namespace common
} // namespace chat

