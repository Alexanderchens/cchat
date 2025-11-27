# Gateway Service
set(GATEWAY_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/GatewayService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ServerSocket.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ClientConnection.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ConnectionManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/GrpcClientManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ConsulClient.cpp
)

add_executable(gateway_service ${GATEWAY_SOURCES})

target_include_directories(gateway_service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_BINARY_DIR}/common  # For generated protobuf headers
)

target_link_libraries(gateway_service PRIVATE
    common_lib
)

# 链接libcurl（ConsulClient需要）
find_package(CURL QUIET)
if(CURL_FOUND)
    target_link_libraries(gateway_service PRIVATE ${CURL_LIBRARIES})
    target_include_directories(gateway_service PRIVATE ${CURL_INCLUDE_DIRS})
else()
    # 尝试使用pkg-config
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(CURL libcurl)
        if(CURL_FOUND)
            target_link_libraries(gateway_service PRIVATE ${CURL_LIBRARIES})
            target_include_directories(gateway_service PRIVATE ${CURL_INCLUDE_DIRS})
        endif()
    endif()
endif()

# 如果还是找不到，尝试直接链接（macOS通常有系统curl）
if(NOT CURL_FOUND)
    target_link_libraries(gateway_service PRIVATE curl)
endif()

