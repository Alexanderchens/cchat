#include <iostream>
#include "Logger.h"
#include "Message.h"

#define TEST(name) bool test_##name()
#define ASSERT(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ << " - " << #condition << std::endl; \
            return false; \
        } \
    } while(0)

#define RUN_TEST(name) \
    do { \
        std::cout << "Running test: " << #name << "..." << std::endl; \
        if (test_##name()) { \
            std::cout << "PASSED: " << #name << std::endl; \
            passed++; \
        } else { \
            std::cout << "FAILED: " << #name << std::endl; \
            failed++; \
        } \
    } while(0)

using namespace chat::common;

TEST(private_message) {
    Message msg(MessageType::PRIVATE_MESSAGE, "alice", "bob", "Hello!");
    
    ASSERT(msg.getType() == MessageType::PRIVATE_MESSAGE);
    ASSERT(msg.getFrom() == "alice");
    ASSERT(msg.getTo() == "bob");
    ASSERT(msg.getContent() == "Hello!");
    
    return true;
}

TEST(group_message) {
    Message msg(MessageType::GROUP_MESSAGE, "alice", "group_001", "Hello group!");
    
    ASSERT(msg.getType() == MessageType::GROUP_MESSAGE);
    ASSERT(msg.getFrom() == "alice");
    ASSERT(msg.getTo() == "group_001");
    ASSERT(msg.getContent() == "Hello group!");
    
    return true;
}

TEST(message_serialization_roundtrip) {
    Message original(MessageType::PRIVATE_MESSAGE, "user1", "user2", "Test message");
    std::string serialized = original.serialize();
    
    Message deserialized = Message::deserialize(serialized);
    
    ASSERT(deserialized.getType() == original.getType());
    ASSERT(deserialized.getFrom() == original.getFrom());
    ASSERT(deserialized.getTo() == original.getTo());
    ASSERT(deserialized.getContent() == original.getContent());
    
    return true;
}

TEST(message_with_special_characters) {
    std::string content = "Hello! This is a test message with special chars: @#$%^&*()";
    Message msg(MessageType::PRIVATE_MESSAGE, "user1", "user2", content);
    
    std::string serialized = msg.serialize();
    Message deserialized = Message::deserialize(serialized);
    
    ASSERT(deserialized.getContent() == content);
    
    return true;
}

TEST(message_timestamp) {
    Message msg(MessageType::PRIVATE_MESSAGE, "user1", "user2", "Test");
    int64_t timestamp = msg.getTimestamp();
    
    ASSERT(timestamp > 0);
    
    // 时间戳应该是当前时间附近（允许1分钟误差）
    time_t now = time(nullptr);
    ASSERT(std::abs(static_cast<long>(timestamp - now)) < 60);
    
    return true;
}

int main() {
    std::cout << "=== Running Message Service Tests ===" << std::endl;
    
    Logger::getInstance().setLogLevel(LogLevel::WARN);
    
    int passed = 0;
    int failed = 0;
    
    RUN_TEST(private_message);
    RUN_TEST(group_message);
    RUN_TEST(message_serialization_roundtrip);
    RUN_TEST(message_with_special_characters);
    RUN_TEST(message_timestamp);
    
    std::cout << "\n=== Test Results ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}

