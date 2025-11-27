#ifndef CHAT_CLIENT_MESSAGE_RECEIVER_H
#define CHAT_CLIENT_MESSAGE_RECEIVER_H

#include "ClientSocket.h"
#include "Message.h"
#include <thread>
#include <atomic>
#include <functional>
#include <queue>
#include <mutex>
#include <condition_variable>

namespace chat {
namespace client {

class MessageReceiver {
public:
    using MessageCallback = std::function<void(const chat::common::Message&)>;
    
    MessageReceiver(ClientSocket* socket);
    ~MessageReceiver();
    
    void start();
    void stop();
    bool isRunning() const;
    
    void setMessageCallback(MessageCallback callback);
    void setErrorCallback(std::function<void(const std::string&)> callback);
    
    // 获取消息队列
    bool hasMessage();
    chat::common::Message popMessage();
    
private:
    ClientSocket* socket_;
    std::atomic<bool> running_;
    std::thread receiver_thread_;
    
    MessageCallback message_callback_;
    std::function<void(const std::string&)> error_callback_;
    
    std::queue<chat::common::Message> message_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_condition_;
    
    void receiverLoop();
    void handleMessage(const chat::common::Message& msg);
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_MESSAGE_RECEIVER_H

