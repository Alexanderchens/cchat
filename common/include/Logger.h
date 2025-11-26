#ifndef CHAT_COMMON_LOGGER_H
#define CHAT_COMMON_LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <memory>

namespace chat {
namespace common {

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERROR = 3
};

class Logger {
public:
    static Logger& getInstance();
    
    void setLogFile(const std::string& filename);
    void setLogLevel(LogLevel level);
    
    void debug(const std::string& message);
    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);
    
    void log(LogLevel level, const std::string& message);
    
private:
    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    std::string levelToString(LogLevel level);
    std::string getCurrentTime();
    
    std::ofstream log_file_;
    LogLevel log_level_;
    std::mutex mutex_;
    bool use_file_;
};

// 便捷宏
#define LOG_DEBUG(msg) chat::common::Logger::getInstance().debug(msg)
#define LOG_INFO(msg) chat::common::Logger::getInstance().info(msg)
#define LOG_WARN(msg) chat::common::Logger::getInstance().warn(msg)
#define LOG_ERROR(msg) chat::common::Logger::getInstance().error(msg)

} // namespace common
} // namespace chat

#endif // CHAT_COMMON_LOGGER_H

