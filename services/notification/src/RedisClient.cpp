#include "../include/RedisClient.h"
#include "Logger.h"
#include <hiredis/hiredis.h>
#include <cstring>
#include <sstream>

namespace chat {
namespace notification {

RedisClient::RedisClient(const std::string& host, int port)
    : host_(host)
    , port_(port)
    , context_(nullptr) {
}

RedisClient::~RedisClient() {
    disconnect();
}

bool RedisClient::connect() {
    struct timeval timeout = {1, 500000}; // 1.5 seconds
    context_ = redisConnectWithTimeout(host_.c_str(), port_, timeout);
    
    if (!context_ || ((redisContext*)context_)->err) {
        if (context_) {
            LOG_ERROR("Redis connection error: " + std::string(((redisContext*)context_)->errstr));
            redisFree((redisContext*)context_);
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
        redisFree((redisContext*)context_);
        context_ = nullptr;
    }
}

bool RedisClient::pushNotification(const std::string& queue_key, const std::string& notification_data) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "LPUSH %s %s", 
                                                  queue_key.c_str(), notification_data.c_str());
    
    if (!reply) {
        LOG_ERROR("Redis LPUSH command failed");
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_INTEGER);
    freeReplyObject(reply);
    return success;
}

std::vector<std::string> RedisClient::popNotifications(const std::string& queue_key, int count) {
    std::vector<std::string> notifications;
    
    if (!context_) {
        return notifications;
    }
    
    for (int i = 0; i < count; ++i) {
        redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "RPOP %s", 
                                                     queue_key.c_str());
        
        if (!reply || reply->type != REDIS_REPLY_STRING) {
            if (reply) freeReplyObject(reply);
            break;
        }
        
        notifications.push_back(std::string(reply->str));
        freeReplyObject(reply);
    }
    
    return notifications;
}

int RedisClient::getQueueLength(const std::string& queue_key) {
    if (!context_) {
        return 0;
    }
    
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "LLEN %s", queue_key.c_str());
    
    if (!reply || reply->type != REDIS_REPLY_INTEGER) {
        if (reply) freeReplyObject(reply);
        return 0;
    }
    
    int length = reply->integer;
    freeReplyObject(reply);
    return length;
}

bool RedisClient::saveNotification(const std::string& key, const std::string& notification_data, int expire_seconds) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply;
    if (expire_seconds > 0) {
        reply = (redisReply*)redisCommand((redisContext*)context_, "SETEX %s %d %s", 
                                         key.c_str(), expire_seconds, notification_data.c_str());
    } else {
        reply = (redisReply*)redisCommand((redisContext*)context_, "SET %s %s", 
                                         key.c_str(), notification_data.c_str());
    }
    
    if (!reply) {
        LOG_ERROR("Redis SET command failed");
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_STATUS && strcmp(reply->str, "OK") == 0);
    freeReplyObject(reply);
    return success;
}

std::string RedisClient::getNotification(const std::string& key) {
    if (!context_) {
        return "";
    }
    
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "GET %s", key.c_str());
    if (!reply || reply->type != REDIS_REPLY_STRING) {
        if (reply) freeReplyObject(reply);
        return "";
    }
    
    std::string value = reply->str;
    freeReplyObject(reply);
    return value;
}

bool RedisClient::deleteNotification(const std::string& key) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "DEL %s", key.c_str());
    if (!reply) {
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_INTEGER && reply->integer > 0);
    freeReplyObject(reply);
    return success;
}

bool RedisClient::addToList(const std::string& list_key, const std::string& value) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "RPUSH %s %s", 
                                                   list_key.c_str(), value.c_str());
    
    if (!reply) {
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_INTEGER);
    freeReplyObject(reply);
    return success;
}

std::vector<std::string> RedisClient::getList(const std::string& list_key, int start, int end) {
    std::vector<std::string> result;
    
    if (!context_) {
        return result;
    }
    
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "LRANGE %s %d %d", 
                                                  list_key.c_str(), start, end);
    
    if (!reply || reply->type != REDIS_REPLY_ARRAY) {
        if (reply) freeReplyObject(reply);
        return result;
    }
    
    for (size_t i = 0; i < reply->elements; ++i) {
        if (reply->element[i]->type == REDIS_REPLY_STRING) {
            result.push_back(std::string(reply->element[i]->str));
        }
    }
    
    freeReplyObject(reply);
    return result;
}

bool RedisClient::removeFromList(const std::string& list_key, const std::string& value) {
    if (!context_) {
        return false;
    }
    
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "LREM %s 1 %s", 
                                                  list_key.c_str(), value.c_str());
    
    if (!reply) {
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_INTEGER);
    freeReplyObject(reply);
    return success;
}

int RedisClient::getListLength(const std::string& list_key) {
    if (!context_) {
        return 0;
    }
    
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "LLEN %s", list_key.c_str());
    
    if (!reply || reply->type != REDIS_REPLY_INTEGER) {
        if (reply) freeReplyObject(reply);
        return 0;
    }
    
    int length = reply->integer;
    freeReplyObject(reply);
    return length;
}

} // namespace notification
} // namespace chat

