# 测试配置
enable_testing()

# 查找测试框架（使用Google Test）
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    message(STATUS "GTest not found, using simple test framework")
    set(USE_SIMPLE_TEST TRUE)
endif()

# 测试可执行文件
if(USE_SIMPLE_TEST)
    # 简单测试框架
    add_executable(test_common ${CMAKE_SOURCE_DIR}/tests/test_common.cpp)
    add_executable(test_auth ${CMAKE_SOURCE_DIR}/tests/test_auth.cpp)
    add_executable(test_message ${CMAKE_SOURCE_DIR}/tests/test_message.cpp)
    add_executable(test_group ${CMAKE_SOURCE_DIR}/tests/test_group.cpp)
    
    target_include_directories(test_common PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    target_include_directories(test_auth PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    target_include_directories(test_message PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    target_include_directories(test_group PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    
    target_link_libraries(test_common PRIVATE common_lib)
    target_link_libraries(test_auth PRIVATE common_lib)
    target_link_libraries(test_message PRIVATE common_lib)
    target_link_libraries(test_group PRIVATE common_lib)
    
    add_test(NAME CommonTests COMMAND test_common)
    add_test(NAME AuthTests COMMAND test_auth)
    add_test(NAME MessageTests COMMAND test_message)
    add_test(NAME GroupTests COMMAND test_group)
else()
    # Google Test
    include(GoogleTest)
    
    add_executable(test_common ${CMAKE_SOURCE_DIR}/tests/test_common.cpp)
    add_executable(test_auth ${CMAKE_SOURCE_DIR}/tests/test_auth.cpp)
    add_executable(test_message ${CMAKE_SOURCE_DIR}/tests/test_message.cpp)
    add_executable(test_group ${CMAKE_SOURCE_DIR}/tests/test_group.cpp)
    
    target_include_directories(test_common PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    target_include_directories(test_auth PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    target_include_directories(test_message PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    target_include_directories(test_group PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    
    target_link_libraries(test_common PRIVATE common_lib GTest::GTest GTest::Main)
    target_link_libraries(test_auth PRIVATE common_lib GTest::GTest GTest::Main)
    target_link_libraries(test_message PRIVATE common_lib GTest::GTest GTest::Main)
    target_link_libraries(test_group PRIVATE common_lib GTest::GTest GTest::Main)
    
    gtest_discover_tests(test_common)
    gtest_discover_tests(test_auth)
    gtest_discover_tests(test_message)
    gtest_discover_tests(test_group)
endif()

# 集成测试脚本
add_custom_target(run_integration_tests
    COMMAND bash ${CMAKE_SOURCE_DIR}/tests/scripts/integration_test.sh
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Running integration tests"
)

