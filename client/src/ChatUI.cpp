#include "ChatUI.h"
#include "Logger.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <algorithm>

namespace chat {
namespace client {

ChatUI::ChatUI()
    : max_history_lines_(100) {
}

ChatUI::~ChatUI() {
    cleanup();
}

void ChatUI::initialize() {
    clearScreen();
    printHeader();
}

void ChatUI::cleanup() {
    // 清理资源
}

void ChatUI::displayMessage(const chat::common::Message& msg) {
    std::lock_guard<std::mutex> lock(display_mutex_);
    
    printMessage(msg);
    
    // 添加到历史记录
    message_history_.push_back(msg.getFrom() + ": " + msg.getContent());
    if (message_history_.size() > max_history_lines_) {
        message_history_.erase(message_history_.begin());
    }
}

void ChatUI::displaySystemMessage(const std::string& msg) {
    std::lock_guard<std::mutex> lock(display_mutex_);
    
    std::cout << "\033[33m[SYSTEM] " << msg << "\033[0m" << std::endl;
    
    message_history_.push_back("[SYSTEM] " + msg);
    if (message_history_.size() > max_history_lines_) {
        message_history_.erase(message_history_.begin());
    }
}

void ChatUI::displayError(const std::string& error) {
    std::lock_guard<std::mutex> lock(display_mutex_);
    
    std::cout << "\033[31m[ERROR] " << error << "\033[0m" << std::endl;
    
    message_history_.push_back("[ERROR] " + error);
    if (message_history_.size() > max_history_lines_) {
        message_history_.erase(message_history_.begin());
    }
}

void ChatUI::displayInfo(const std::string& info) {
    std::lock_guard<std::mutex> lock(display_mutex_);
    
    std::cout << "\033[36m[INFO] " << info << "\033[0m" << std::endl;
    
    message_history_.push_back("[INFO] " + info);
    if (message_history_.size() > max_history_lines_) {
        message_history_.erase(message_history_.begin());
    }
}

void ChatUI::displayUserList(const std::vector<std::string>& users) {
    std::lock_guard<std::mutex> lock(display_mutex_);
    
    std::cout << "\n=== Online Users (" << users.size() << ") ===" << std::endl;
    for (const auto& user : users) {
        std::cout << "  - " << user << std::endl;
    }
    std::cout << "========================\n" << std::endl;
}

void ChatUI::displayGroupList(const std::vector<std::string>& groups) {
    std::lock_guard<std::mutex> lock(display_mutex_);
    
    std::cout << "\n=== Groups (" << groups.size() << ") ===" << std::endl;
    for (const auto& group : groups) {
        std::cout << "  - " << group << std::endl;
    }
    std::cout << "=====================\n" << std::endl;
}

std::string ChatUI::getUserInput() {
    printPrompt();
    
    std::string input;
    std::getline(std::cin, input);
    return input;
}

void ChatUI::setPrompt(const std::string& prompt) {
    current_prompt_ = prompt;
}

void ChatUI::refresh() {
    clearScreen();
    printHeader();
    
    // 重新显示历史消息
    for (const auto& msg : message_history_) {
        std::cout << msg << std::endl;
    }
    
    printStatusBar();
}

void ChatUI::clearScreen() {
    std::cout << "\033[2J\033[H";
}

void ChatUI::setStatus(const std::string& status) {
    current_status_ = status;
}

void ChatUI::setUsername(const std::string& username) {
    current_username_ = username;
}

void ChatUI::printHeader() {
    std::cout << "╔══════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║          cchat Client v1.0                          ║" << std::endl;
    if (!current_username_.empty()) {
        std::cout << "║  User: " << std::setw(47) << std::left << current_username_ << "║" << std::endl;
    }
    std::cout << "╚══════════════════════════════════════════════════════════╝" << std::endl;
    std::cout << std::endl;
}

void ChatUI::printMessage(const chat::common::Message& msg) {
    std::string timestamp_str = formatTimestamp(msg.getTimestamp());
    std::string from = msg.getFrom().empty() ? "System" : msg.getFrom();
    
    std::cout << "\033[90m[" << timestamp_str << "]\033[0m "
              << "\033[32m" << from << "\033[0m: "
              << msg.getContent() << std::endl;
}

void ChatUI::printPrompt() {
    std::cout << "\033[33m> \033[0m";
    std::cout.flush();
}

void ChatUI::printStatusBar() {
    if (!current_status_.empty()) {
        std::cout << "\033[90m───────────────────────────────────────────────────────────\033[0m" << std::endl;
        std::cout << "\033[90mStatus: " << current_status_ << "\033[0m" << std::endl;
    }
}

std::string ChatUI::formatTimestamp(int64_t timestamp) {
    if (timestamp == 0) {
        timestamp = time(nullptr);
    }
    
    std::time_t time = static_cast<std::time_t>(timestamp);
    std::tm* tm_info = std::localtime(&time);
    
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(2) << tm_info->tm_hour << ":"
        << std::setw(2) << tm_info->tm_min << ":"
        << std::setw(2) << tm_info->tm_sec;
    
    return oss.str();
}

void ChatUI::displayReconnectCountdown(int seconds, int max_attempts, int current_attempt) {
    std::lock_guard<std::mutex> lock(display_mutex_);
    // 使用 \r 回到行首，\033[K 清除到行尾
    std::cout << "\r\033[K\033[33m[RECONNECT] Attempting to reconnect (" 
              << current_attempt << "/" << max_attempts << ")... Retrying in " 
              << seconds << " seconds\033[0m" << std::flush;
}

void ChatUI::clearReconnectCountdown() {
    std::lock_guard<std::mutex> lock(display_mutex_);
    // 清除当前行的倒计时显示
    std::cout << "\r\033[K" << std::flush;
}

} // namespace client
} // namespace chat

