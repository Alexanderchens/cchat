# Client
set(CLIENT_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ClientSocket.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ProtocolHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MessageReceiver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ChatUI.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/CommandParser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/CommandExecutor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ChatClient.cpp
)

add_executable(chat_client ${CLIENT_SOURCES})

target_include_directories(chat_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common/include
)

target_link_libraries(chat_client PRIVATE
    common_lib
)

# 线程库
find_package(Threads REQUIRED)
target_link_libraries(chat_client PRIVATE Threads::Threads)

