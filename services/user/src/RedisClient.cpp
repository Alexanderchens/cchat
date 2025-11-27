#include "../include/RedisClient.h"
#include "Logger.h"
#include <hiredis/hiredis.h>
#include <cstring>
#include <sstream>

namespace chat {
namespace user {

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

std::string RedisClient::getOnlineUsersSetKey() {
    return "users:online";
}

bool RedisClient::setUserOnline(const std::string& username) {
    if (!context_) {
        return false;
    }
    
    std::string key = getOnlineUsersSetKey();
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "SADD %s %s", key.c_str(), username.c_str());
    
    if (!reply) {
        LOG_ERROR("Redis SADD command failed");
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_INTEGER);
    freeReplyObject(reply);
    return success;
}

bool RedisClient::setUserOffline(const std::string& username) {
    if (!context_) {
        return false;
    }
    
    std::string key = getOnlineUsersSetKey();
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "SREM %s %s", key.c_str(), username.c_str());
    
    if (!reply) {
        LOG_ERROR("Redis SREM command failed");
        return false;
    }
    
    bool success = (reply->type == REDIS_REPLY_INTEGER);
    freeReplyObject(reply);
    return success;
}

bool RedisClient::isUserOnline(const std::string& username) {
    if (!context_) {
        return false;
    }
    
    std::string key = getOnlineUsersSetKey();
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "SISMEMBER %s %s", key.c_str(), username.c_str());
    
    if (!reply) {
        return false;
    }
    
    bool is_member = (reply->type == REDIS_REPLY_INTEGER && reply->integer == 1);
    freeReplyObject(reply);
    return is_member;
}

std::vector<std::string> RedisClient::getOnlineUsers(int limit, int offset) {
    std::vector<std::string> users;
    
    if (!context_) {
        return users;
    }
    
    std::string key = getOnlineUsersSetKey();
    
    // 使用SMEMBERS获取所有在线用户
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "SMEMBERS %s", key.c_str());
    
    if (!reply || reply->type != REDIS_REPLY_ARRAY) {
        if (reply) freeReplyObject(reply);
        return users;
    }
    
    int start = offset;
    int end = offset + limit;
    int count = reply->elements;
    
    if (end > count) {
        end = count;
    }
    
    for (int i = start; i < end; ++i) {
        if (reply->element[i]->type == REDIS_REPLY_STRING) {
            users.push_back(std::string(reply->element[i]->str));
        }
    }
    
    freeReplyObject(reply);
    return users;
}

int RedisClient::getOnlineUserCount() {
    if (!context_) {
        return 0;
    }
    
    std::string key = getOnlineUsersSetKey();
    redisReply* reply = (redisReply*)redisCommand((redisContext*)context_, "SCARD %s", key.c_str());
    
    if (!reply || reply->type != REDIS_REPLY_INTEGER) {
        if (reply) freeReplyObject(reply);
        return 0;
    }
    
    int count = reply->integer;
    freeReplyObject(reply);
    return count;
}

} // namespace user
} // namespace chat

