#include <iostream>
#include <cassert>
#include <cstring>
#include "Message.h"
#include "Logger.h"

// 简单测试框架
#define TEST(name) void test_##name()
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

bool test_message_serialization() {
    using namespace chat::common;
    
    Message msg(MessageType::PRIVATE_MESSAGE, "alice", "bob", "Hello, Bob!");
    std::string serialized = msg.serialize();
    
    ASSERT(serialized.length() > 0);
    
    Message deserialized = Message::deserialize(serialized);
    ASSERT(deserialized.getType() == MessageType::PRIVATE_MESSAGE);
    ASSERT(deserialized.getFrom() == "alice");
    ASSERT(deserialized.getTo() == "bob");
    ASSERT(deserialized.getContent() == "Hello, Bob!");
    
    return true;
}

bool test_message_types() {
    using namespace chat::common;
    
    Message msg1(MessageType::LOGIN_REQUEST, "user", "server", "password");
    ASSERT(msg1.getType() == MessageType::LOGIN_REQUEST);
    
    Message msg2(MessageType::GROUP_MESSAGE, "alice", "group_001", "Hello group!");
    ASSERT(msg2.getType() == MessageType::GROUP_MESSAGE);
    
    return true;
}

bool test_logger() {
    using namespace chat::common;
    
    Logger& logger = Logger::getInstance();
    logger.setLogLevel(LogLevel::INFO);
    
    // 测试日志输出（不应该崩溃）
    logger.debug("Debug message");
    logger.info("Info message");
    logger.warn("Warning message");
    logger.error("Error message");
    
    return true;
}

int main() {
    std::cout << "=== Running Common Module Tests ===" << std::endl;
    
    int passed = 0;
    int failed = 0;
    
    RUN_TEST(message_serialization);
    RUN_TEST(message_types);
    RUN_TEST(logger);
    
    std::cout << "\n=== Test Results ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}

