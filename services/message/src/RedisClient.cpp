#include "../include/RedisClient.h"
#include "Logger.h"
#include <hiredis/hiredis.h>
#include <cstring>

namespace chat {
namespace message {

RedisClient::RedisClient(const std::string& host, int port)
    : host_(host)
    , port_(port)
    , context_(nullptr) {
}

RedisClient::~RedisClient() {
    disconnect();
}

bool RedisClient::connect() {
    struct timeval timeout = {1, 500000};
    context_ = redisConnectWithTimeout(host_.c_str(), port_, timeout);
    
    if (!context_ || context_->err) {
        if (context_) {
            LOG_ERROR("Redis connection error: " + std::string(context_->errstr));
            redisFree(context_);
            context_ = nullptr;
        } else {
            LOG_ERROR("Redis connection error: can't allocate redis context");
        }
        return false;
    }
    
    LOG_INFO("Connected to Redis at " + host_ + ":" + std::to_string(port_));
    return true;
}

void RedisClient::disconnect() {
    if (context_) {
        redisFree(context_);
        context_ = nullptr;
    }
}

bool RedisClient::lpush(const std::string& key, const std::string& value) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply = (redisReply*)redisCommand(context_, "LPUSH %s %s", 
                                                  key.c_str(), value.c_str());
    if (!reply) {
        LOG_ERROR("Redis LPUSH command failed");
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_INTEGER);
    freeReplyObject(reply);
    return success;
}

std::string RedisClient::rpop(const std::string& key) {
    if (!context_) {
        return "";
    }
    
    redisReply* reply = (redisReply*)redisCommand(context_, "RPOP %s", key.c_str());
    if (!reply || reply->type != REDIS_REPLY_STRING) {
        if (reply) freeReplyObject(reply);
        return "";
    }
    
    std::string value = reply->str;
    freeReplyObject(reply);
    return value;
}

bool RedisClient::exists(const std::string& key) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply = (redisReply*)redisCommand(context_, "EXISTS %s", key.c_str());
    if (!reply) {
        return false;
    }
    
    bool exists = (reply->type == REDIS_REPLY_INTEGER && reply->integer > 0);
    freeReplyObject(reply);
    return exists;
}

bool RedisClient::publish(const std::string& channel, const std::string& message) {
    if (!context_ && !connect()) {
        LOG_ERROR("Redis not connected, failed to publish.");
        return false;
    }
    redisReply* reply = (redisReply*)redisCommand(context_, "PUBLISH %s %s", channel.c_str(), message.c_str());
    if (reply == nullptr) {
        LOG_ERROR("Redis PUBLISH command failed: " + std::string(context_->errstr));
        disconnect();
        return false;
    }
    bool success = (reply->type == REDIS_REPLY_INTEGER);
    freeReplyObject(reply);
    return success;
}

} // namespace message
} // namespace chat

