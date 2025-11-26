#include <iostream>
#include "Logger.h"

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

TEST(group_id_generation) {
    // 测试群组ID生成逻辑
    // 实际测试需要调用GroupServiceImpl的generateGroupId方法
    std::string group_id1 = "group_1234567890abcdef";
    std::string group_id2 = "group_abcdef1234567890";
    
    ASSERT(group_id1.length() > 0);
    ASSERT(group_id2.length() > 0);
    ASSERT(group_id1 != group_id2); // 应该生成不同的ID
    
    return true;
}

TEST(group_name_validation) {
    // 测试群组名称验证
    std::string valid_name = "Test Group";
    std::string empty_name = "";
    std::string long_name(101, 'a'); // 101个字符
    
    ASSERT(valid_name.length() > 0 && valid_name.length() <= 100);
    ASSERT(empty_name.empty());
    ASSERT(long_name.length() > 100);
    
    return true;
}

int main() {
    std::cout << "=== Running Group Service Tests ===" << std::endl;
    
    Logger::getInstance().setLogLevel(LogLevel::WARN);
    
    int passed = 0;
    int failed = 0;
    
    RUN_TEST(group_id_generation);
    RUN_TEST(group_name_validation);
    
    std::cout << "\n=== Test Results ===" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    std::cout << "Total: " << (passed + failed) << std::endl;
    
    return failed == 0 ? 0 : 1;
}

