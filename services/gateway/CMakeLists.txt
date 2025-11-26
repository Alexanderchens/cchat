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
)

target_link_libraries(gateway_service PRIVATE
    common_lib
)

