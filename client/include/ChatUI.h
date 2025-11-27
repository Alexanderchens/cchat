#ifndef CHAT_CLIENT_CHAT_UI_H
#define CHAT_CLIENT_CHAT_UI_H

#include "Message.h"
#include <string>
#include <vector>
#include <mutex>

namespace chat {
namespace client {

class ChatUI {
public:
    ChatUI();
    ~ChatUI();
    
    void initialize();
    void cleanup();
    
    // 显示消息
    void displayMessage(const chat::common::Message& msg);
    void displaySystemMessage(const std::string& msg);
    void displayError(const std::string& error);
    void displayInfo(const std::string& info);
    
    // 显示列表
    void displayUserList(const std::vector<std::string>& users);
    void displayGroupList(const std::vector<std::string>& groups);
    
    // 输入处理
    std::string getUserInput();
    void setPrompt(const std::string& prompt);
    
    // 界面刷新
    void refresh();
    void clearScreen();
    
    // 状态显示
    void setStatus(const std::string& status);
    void setUsername(const std::string& username);
    
    // 倒计时显示（在同一行刷新）
    void displayReconnectCountdown(int seconds, int max_attempts, int current_attempt);
    void clearReconnectCountdown();
    
private:
    std::mutex display_mutex_;
    std::string current_prompt_;
    std::string current_status_;
    std::string current_username_;
    std::vector<std::string> message_history_;
    int max_history_lines_;
    
    void printHeader();
    void printMessage(const chat::common::Message& msg);
    void printPrompt();
    void printStatusBar();
    std::string formatTimestamp(int64_t timestamp);
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_CHAT_UI_H

