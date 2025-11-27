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
    bool showStatus();  // 显示连接状态
    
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
    
    // 群组名称到ID的映射
    std::map<std::string, std::string> group_name_to_id_;
    std::mutex group_map_mutex_;
    
    // 心跳包和自动重连
    std::thread heartbeat_thread_;
    std::atomic<bool> heartbeat_running_;
    std::atomic<bool> reconnect_enabled_;
    std::chrono::steady_clock::time_point last_heartbeat_time_;
    std::mutex heartbeat_mutex_;
    std::atomic<bool> is_reconnecting_;
    std::atomic<int> reconnect_attempts_;
    const int max_reconnect_attempts_ = 5;  // 最大重连次数
    
    void setupCallbacks();
    void handleReceivedMessage(const chat::common::Message& msg);
    void handleError(const std::string& error);
    void processUserInput(const std::string& input);
    bool sendMessage(const chat::common::Message& msg);
    void updateGroupMap(const std::string& group_id, const std::string& group_name);
    std::string findGroupIdByName(const std::string& group_name);
    
    // 心跳包和自动重连
    void startHeartbeat();
    void stopHeartbeat();
    void heartbeatLoop();
    bool reconnect();
    void reconnectWithCountdown();
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_CHAT_CLIENT_H

