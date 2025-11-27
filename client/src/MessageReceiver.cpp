#include "MessageReceiver.h"
#include "Logger.h"
#include <thread>
#include <chrono>

namespace chat {
namespace client {

MessageReceiver::MessageReceiver(ClientSocket* socket)
    : socket_(socket)
    , running_(false) {
}

MessageReceiver::~MessageReceiver() {
    stop();
}

void MessageReceiver::start() {
    if (running_) {
        return;
    }
    
    running_ = true;
    receiver_thread_ = std::thread(&MessageReceiver::receiverLoop, this);
}

void MessageReceiver::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    queue_condition_.notify_all();
    
    if (receiver_thread_.joinable()) {
        receiver_thread_.join();
    }
}

bool MessageReceiver::isRunning() const {
    return running_;
}

void MessageReceiver::setMessageCallback(MessageCallback callback) {
    message_callback_ = callback;
}

void MessageReceiver::setErrorCallback(std::function<void(const std::string&)> callback) {
    error_callback_ = callback;
}

bool MessageReceiver::hasMessage() {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    return !message_queue_.empty();
}

chat::common::Message MessageReceiver::popMessage() {
    std::unique_lock<std::mutex> lock(queue_mutex_);
    queue_condition_.wait(lock, [this] { return !message_queue_.empty(); });
    
    chat::common::Message msg = message_queue_.front();
    message_queue_.pop();
    return msg;
}

void MessageReceiver::receiverLoop() {
    while (running_) {
        if (!socket_->isConnected()) {
            if (error_callback_) {
                error_callback_("Connection lost");
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }
        
        if (socket_->hasMessage()) {
            chat::common::Message* msg = socket_->receiveMessage();
            if (msg) {
                handleMessage(*msg);
                delete msg;
            } else {
                // 接收失败，可能连接断开
                if (error_callback_) {
                    error_callback_("Failed to receive message");
                }
            }
        } else {
            // 短暂休眠避免CPU占用过高
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}

void MessageReceiver::handleMessage(const chat::common::Message& msg) {
    // 添加到消息队列
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        message_queue_.push(msg);
    }
    queue_condition_.notify_one();
    
    // 调用回调函数
    if (message_callback_) {
        message_callback_(msg);
    }
}

} // namespace client
} // namespace chat

