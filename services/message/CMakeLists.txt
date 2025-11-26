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
)

target_link_libraries(message_service PRIVATE
    common_lib
)

