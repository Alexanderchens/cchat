#ifndef CHAT_MESSAGE_MESSAGE_QUEUE_PROCESSOR_H
#define CHAT_MESSAGE_MESSAGE_QUEUE_PROCESSOR_H

#include <thread>
#include <atomic>

namespace chat {
namespace message {

// 前向声明（实现文件中会包含完整的定义）
class RedisClient;

class MessageQueueProcessor {
public:
    MessageQueueProcessor(RedisClient* redis_client);
    ~MessageQueueProcessor();
    
    void start();
    void stop();
    bool isRunning() const { return running_; }
    
private:
    RedisClient* redis_client_;
    std::thread processor_thread_;
    std::atomic<bool> running_;
    
    void processQueue();
    void processMessage(const std::string& message_data);
};

} // namespace message
} // namespace chat

#endif // CHAT_MESSAGE_MESSAGE_QUEUE_PROCESSOR_H

