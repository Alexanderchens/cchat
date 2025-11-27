# Message Service
set(MESSAGE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MessageService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MessageServiceImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DatabaseManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/RedisClient.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MessageQueueProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ConsulClient.cpp
)

add_executable(message_service ${MESSAGE_SOURCES})

target_include_directories(message_service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_BINARY_DIR}/common  # For generated protobuf headers
    ${CMAKE_SOURCE_DIR}/common/include  # For common headers like Message.h
)

target_link_libraries(message_service PRIVATE
    common_lib
)

# 链接libcurl（ConsulClient需要）
find_package(CURL QUIET)
if(CURL_FOUND)
    target_link_libraries(message_service PRIVATE ${CURL_LIBRARIES})
    target_include_directories(message_service PRIVATE ${CURL_INCLUDE_DIRS})
else()
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(CURL libcurl)
        if(CURL_FOUND)
            target_link_libraries(message_service PRIVATE ${CURL_LIBRARIES})
            target_include_directories(message_service PRIVATE ${CURL_INCLUDE_DIRS})
        endif()
    endif()
endif()

if(NOT CURL_FOUND)
    target_link_libraries(message_service PRIVATE curl)
endif()

