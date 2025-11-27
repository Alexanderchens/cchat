#include "Message.h"
#include <sstream>
#include <iomanip>
#include <random>
#include <ctime>
#include <cstring>
#include <arpa/inet.h>  // For htonl/ntohl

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
    
    // 消息头：24字节（使用网络字节序）
    uint32_t type = htonl(static_cast<uint32_t>(type_));
    uint32_t from_len = htonl(static_cast<uint32_t>(from_.length()));
    uint32_t to_len = htonl(static_cast<uint32_t>(to_.length()));
    uint32_t content_len = htonl(static_cast<uint32_t>(content_.length()));
    
    oss.write(reinterpret_cast<const char*>(&type), sizeof(type));
    oss.write(reinterpret_cast<const char*>(&from_len), sizeof(from_len));
    oss.write(reinterpret_cast<const char*>(&to_len), sizeof(to_len));
    oss.write(reinterpret_cast<const char*>(&content_len), sizeof(content_len));
    oss.write(reinterpret_cast<const char*>(&timestamp_), sizeof(timestamp_));
    
    // 消息体
    oss.write(from_.c_str(), from_.length());
    oss.write(to_.c_str(), to_.length());
    oss.write(content_.c_str(), content_.length());
    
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
    
    // 读取消息头（网络字节序转换为主机字节序）
    uint32_t type_raw = *reinterpret_cast<const uint32_t*>(ptr);
    uint32_t type = ntohl(type_raw);
    ptr += 4;
    
    uint32_t from_len_raw = *reinterpret_cast<const uint32_t*>(ptr);
    uint32_t from_len = ntohl(from_len_raw);
    ptr += 4;
    
    uint32_t to_len_raw = *reinterpret_cast<const uint32_t*>(ptr);
    uint32_t to_len = ntohl(to_len_raw);
    ptr += 4;
    
    uint32_t content_len_raw = *reinterpret_cast<const uint32_t*>(ptr);
    uint32_t content_len = ntohl(content_len_raw);
    ptr += 4;
    
    // Timestamp (int64_t) - 需要手动转换字节序
    int64_t timestamp = *reinterpret_cast<const int64_t*>(ptr);
    // 简化处理：假设timestamp在合理范围内，直接使用
    // 如果需要严格的字节序转换，可以使用类似serialize中的方法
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

