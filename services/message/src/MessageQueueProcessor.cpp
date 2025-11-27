#include "MessageQueueProcessor.h"
#include "../include/RedisClient.h"
#include "RedisClient.h"
#include "Logger.h"
#include <sstream>
#include <chrono>
#include <thread>

namespace chat {
namespace message {

MessageQueueProcessor::MessageQueueProcessor(RedisClient* redis_client)
    : redis_client_(redis_client)
    , running_(false) {
}

MessageQueueProcessor::~MessageQueueProcessor() {
    stop();
}

void MessageQueueProcessor::start() {
    if (running_) {
        return;
    }
    
    running_ = true;
    processor_thread_ = std::thread(&MessageQueueProcessor::processQueue, this);
    LOG_INFO("Message queue processor started");
}

void MessageQueueProcessor::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    if (processor_thread_.joinable()) {
        processor_thread_.join();
    }
    LOG_INFO("Message queue processor stopped");
}

void MessageQueueProcessor::processQueue() {
    const std::string queue_key = "message_queue";
    
    while (running_) {
        try {
            // 从队列中取出消息
            std::string message_data = redis_client_->rpop(queue_key);
            
            if (!message_data.empty()) {
                processMessage(message_data);
            } else {
                // 队列为空，等待一段时间
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        } catch (const std::exception& e) {
            LOG_ERROR("Error processing message queue: " + std::string(e.what()));
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
    }
}

void MessageQueueProcessor::processMessage(const std::string& message_data) {
    // 解析消息数据
    // 格式: message_id|from_user|to_user|group_id|content|timestamp|type
    std::istringstream iss(message_data);
    std::string token;
    std::vector<std::string> parts;
    
    while (std::getline(iss, token, '|')) {
        parts.push_back(token);
    }
    
    if (parts.size() < 7) {
        LOG_WARN("Invalid message format: " + message_data);
        return;
    }
    
    std::string message_id = parts[0];
    std::string from_user = parts[1];
    std::string to_user = parts[2];
    std::string group_id = parts[3];
    std::string content = parts[4];
    int64_t timestamp = std::stoll(parts[5]);
    int type = std::stoi(parts[6]);
    
    LOG_INFO("Processing message: " + message_id + " from " + from_user + " type=" + std::to_string(type));
    
    // 通过Redis发布/订阅机制通知Gateway Service推送消息
    // 使用Redis PUBLISH命令，Gateway Service会订阅这个channel
    std::string channel = "message_push_channel";
    
    // 发布消息到Redis channel，Gateway Service会收到并推送给客户端
    if (!redis_client_->publish(channel, message_data)) {
        LOG_ERROR("Failed to publish message to Redis channel: " + channel);
    } else {
        LOG_INFO("Published message " + message_id + " to channel " + channel);
    }
}

} // namespace message
} // namespace chat

