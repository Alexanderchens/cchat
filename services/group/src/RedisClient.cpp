#include "../include/RedisClient.h"
#include "Logger.h"
#include <hiredis/hiredis.h>
#include <cstring>

namespace chat {
namespace group {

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

bool RedisClient::set(const std::string& key, const std::string& value, int expire_seconds) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply;
    if (expire_seconds > 0) {
        reply = (redisReply*)redisCommand(context_, "SETEX %s %d %s", 
                                         key.c_str(), expire_seconds, value.c_str());
    } else {
        reply = (redisReply*)redisCommand(context_, "SET %s %s", 
                                         key.c_str(), value.c_str());
    }
    
    if (!reply) {
        LOG_ERROR("Redis SET command failed");
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_STATUS && 
                   strcmp(reply->str, "OK") == 0);
    freeReplyObject(reply);
    return success;
}

std::string RedisClient::get(const std::string& key) {
    if (!context_) {
        return "";
    }
    
    redisReply* reply = (redisReply*)redisCommand(context_, "GET %s", key.c_str());
    if (!reply || reply->type != REDIS_REPLY_STRING) {
        if (reply) freeReplyObject(reply);
        return "";
    }
    
    std::string value = reply->str;
    freeReplyObject(reply);
    return value;
}

bool RedisClient::del(const std::string& key) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply = (redisReply*)redisCommand(context_, "DEL %s", key.c_str());
    if (!reply) {
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_INTEGER && reply->integer > 0);
    freeReplyObject(reply);
    return success;
}

} // namespace group
} // namespace chat

