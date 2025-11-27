# User Service
set(USER_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/UserService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/UserServiceImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DatabaseManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/RedisClient.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ConsulClient.cpp
)

add_executable(user_service ${USER_SOURCES})

target_include_directories(user_service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_BINARY_DIR}/common/proto
)

target_link_libraries(user_service PRIVATE
    common_lib
)

# 链接libcurl（ConsulClient需要）
find_package(CURL QUIET)
if(CURL_FOUND)
    target_link_libraries(user_service PRIVATE ${CURL_LIBRARIES})
    target_include_directories(user_service PRIVATE ${CURL_INCLUDE_DIRS})
else()
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(CURL libcurl)
        if(CURL_FOUND)
            target_link_libraries(user_service PRIVATE ${CURL_LIBRARIES})
            target_include_directories(user_service PRIVATE ${CURL_INCLUDE_DIRS})
        endif()
    endif()
endif()

if(NOT CURL_FOUND)
    target_link_libraries(user_service PRIVATE curl)
endif()

if(GRPC_AVAILABLE)
    target_link_libraries(user_service PRIVATE 
        gRPC::grpc++
        gRPC::grpc++_reflection
    )
endif()

