#include "UserServiceImpl.h"
#include "../include/DatabaseManager.h"
#include "../include/RedisClient.h"
#include "Logger.h"
#include <sstream>
#include <ctime>
#include <map>

namespace chat {
namespace user {

UserServiceImpl::UserServiceImpl(const std::string& db_host, int db_port,
                                const std::string& db_name, const std::string& db_user,
                                const std::string& db_password, const std::string& redis_host,
                                int redis_port) {
    db_manager_ = std::make_unique<DatabaseManager>(db_host, db_port, db_name, db_user, db_password);
    redis_client_ = std::make_unique<RedisClient>(redis_host, redis_port);
    
    // 初始化数据库和Redis连接
    if (!initialize()) {
        throw std::runtime_error("Failed to initialize UserServiceImpl");
    }
}

UserServiceImpl::~UserServiceImpl() {
    if (redis_client_) {
        redis_client_->disconnect();
    }
}

bool UserServiceImpl::initialize() {
    if (!db_manager_->initialize()) {
        LOG_ERROR("Failed to initialize database");
        return false;
    }
    
    if (!redis_client_->connect()) {
        LOG_ERROR("Failed to connect to Redis");
        return false;
    }
    
    LOG_INFO("UserServiceImpl initialized successfully");
    return true;
}

grpc::Status UserServiceImpl::GetUserInfo(grpc::ServerContext* context,
                                          const chat::user::GetUserInfoRequest* request,
                                          chat::user::GetUserInfoResponse* response) {
    try {
        std::shared_ptr<UserInfoData> user_info;
        
        if (!request->username().empty()) {
            user_info = db_manager_->getUserInfo(request->username());
        } else if (!request->user_id().empty()) {
            user_info = db_manager_->getUserInfoById(request->user_id());
        } else {
            response->set_success(false);
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Username or user_id must be provided");
        }
        
        if (!user_info) {
            response->set_success(false);
            return grpc::Status(grpc::StatusCode::NOT_FOUND, "User not found");
        }
        
        // 检查Redis中的在线状态（优先）
        bool is_online = redis_client_->isUserOnline(user_info->username);
        
        response->set_success(true);
        auto* user = response->mutable_user();
        user->set_user_id(user_info->user_id);
        user->set_username(user_info->username);
        user->set_is_online(is_online);
        user->set_created_at(user_info->created_at);
        user->set_last_login(user_info->last_login);
        
        return grpc::Status::OK;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in GetUserInfo: " + std::string(e.what()));
        response->set_success(false);
        return grpc::Status(grpc::StatusCode::INTERNAL, "Internal error");
    }
}

grpc::Status UserServiceImpl::UpdateUserInfo(grpc::ServerContext* context,
                                              const chat::user::UpdateUserInfoRequest* request,
                                              chat::user::UpdateUserInfoResponse* response) {
    try {
        if (request->username().empty()) {
            response->set_success(false);
            response->set_message("Username is required");
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Username is required");
        }
        
        std::map<std::string, std::string> fields;
        for (const auto& pair : request->fields()) {
            fields[pair.first] = pair.second;
        }
        
        if (fields.empty()) {
            response->set_success(false);
            response->set_message("No fields to update");
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "No fields to update");
        }
        
        bool success = db_manager_->updateUserInfo(request->username(), fields);
        if (success) {
            response->set_success(true);
            response->set_message("User info updated successfully");
        } else {
            response->set_success(false);
            response->set_message("Failed to update user info");
        }
        
        return grpc::Status::OK;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in UpdateUserInfo: " + std::string(e.what()));
        response->set_success(false);
        response->set_message("Internal error");
        return grpc::Status(grpc::StatusCode::INTERNAL, "Internal error");
    }
}

grpc::Status UserServiceImpl::GetOnlineUsers(grpc::ServerContext* context,
                                              const chat::user::GetOnlineUsersRequest* request,
                                              chat::user::GetOnlineUsersResponse* response) {
    try {
        int limit = request->limit() > 0 ? request->limit() : 100;
        int offset = request->offset() > 0 ? request->offset() : 0;
        
        std::vector<std::string> online_users = redis_client_->getOnlineUsers(limit, offset);
        int total = redis_client_->getOnlineUserCount();
        
        response->set_success(true);
        for (const auto& username : online_users) {
            response->add_usernames(username);
        }
        response->set_total(total);
        
        return grpc::Status::OK;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in GetOnlineUsers: " + std::string(e.what()));
        response->set_success(false);
        return grpc::Status(grpc::StatusCode::INTERNAL, "Internal error");
    }
}

grpc::Status UserServiceImpl::UpdateUserStatus(grpc::ServerContext* context,
                                               const chat::user::UpdateUserStatusRequest* request,
                                               chat::user::UpdateUserStatusResponse* response) {
    try {
        if (request->username().empty()) {
            response->set_success(false);
            response->set_message("Username is required");
            return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Username is required");
        }
        
        bool success = false;
        if (request->is_online()) {
            success = redis_client_->setUserOnline(request->username());
            if (success) {
                // 同时更新数据库
                db_manager_->updateUserStatus(request->username(), true);
            }
        } else {
            success = redis_client_->setUserOffline(request->username());
            if (success) {
                // 同时更新数据库
                db_manager_->updateUserStatus(request->username(), false);
            }
        }
        
        if (success) {
            response->set_success(true);
            response->set_message("User status updated successfully");
        } else {
            response->set_success(false);
            response->set_message("Failed to update user status");
        }
        
        return grpc::Status::OK;
    } catch (const std::exception& e) {
        LOG_ERROR("Exception in UpdateUserStatus: " + std::string(e.what()));
        response->set_success(false);
        response->set_message("Internal error");
        return grpc::Status(grpc::StatusCode::INTERNAL, "Internal error");
    }
}


} // namespace user
} // namespace chat

