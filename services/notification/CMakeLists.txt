# Notification Service
set(NOTIFICATION_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/NotificationService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/NotificationServiceImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/RedisClient.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ConsulClient.cpp
)

add_executable(notification_service ${NOTIFICATION_SOURCES})

target_include_directories(notification_service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_BINARY_DIR}/common/proto
)

target_link_libraries(notification_service PRIVATE
    common_lib
)

# 链接libcurl（ConsulClient需要）
find_package(CURL QUIET)
if(CURL_FOUND)
    target_link_libraries(notification_service PRIVATE ${CURL_LIBRARIES})
    target_include_directories(notification_service PRIVATE ${CURL_INCLUDE_DIRS})
else()
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(CURL libcurl)
        if(CURL_FOUND)
            target_link_libraries(notification_service PRIVATE ${CURL_LIBRARIES})
            target_include_directories(notification_service PRIVATE ${CURL_INCLUDE_DIRS})
        endif()
    endif()
endif()

if(NOT CURL_FOUND)
    target_link_libraries(notification_service PRIVATE curl)
endif()

if(GRPC_AVAILABLE)
    target_link_libraries(notification_service PRIVATE 
        gRPC::grpc++
        gRPC::grpc++_reflection
    )
endif()

