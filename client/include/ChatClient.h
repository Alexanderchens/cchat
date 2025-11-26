#ifndef CHAT_CLIENT_CHAT_CLIENT_H
#define CHAT_CLIENT_CHAT_CLIENT_H

#include "ClientSocket.h"
#include "ProtocolHandler.h"
#include "MessageReceiver.h"
#include "ChatUI.h"
#include "CommandParser.h"
#include "CommandExecutor.h"
#include "Message.h"
#include <string>
#include <atomic>
#include <memory>

namespace chat {
namespace client {

class ChatClient {
public:
    ChatClient();
    ~ChatClient();
    
    bool initialize(const std::string& server_ip, int port);
    void cleanup();
    
    // 认证
    bool login(const std::string& username, const std::string& password);
    bool registerUser(const std::string& username, const std::string& password);
    void logout();
    
    // 运行主循环
    void run();
    void stop();
    
    // 状态
    bool isLoggedIn() const { return logged_in_; }
    std::string getUsername() const { return username_; }
    std::string getToken() const { return token_; }
    
private:
    std::unique_ptr<ClientSocket> socket_;
    std::unique_ptr<MessageReceiver> receiver_;
    std::unique_ptr<ChatUI> ui_;
    std::unique_ptr<CommandParser> parser_;
    std::unique_ptr<CommandExecutor> executor_;
    
    std::atomic<bool> running_;
    std::atomic<bool> logged_in_;
    std::string username_;
    std::string token_;
    std::string server_ip_;
    int server_port_;
    
    void setupCallbacks();
    void handleReceivedMessage(const Message& msg);
    void handleError(const std::string& error);
    void processUserInput(const std::string& input);
    bool sendMessage(const Message& msg);
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_CHAT_CLIENT_H

