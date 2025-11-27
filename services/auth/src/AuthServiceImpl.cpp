#include "AuthServiceImpl.h"
#include "../../common/include/DatabaseManager.h"
#include "../../common/include/RedisClient.h"
#include "SessionManager.h"
#include "Logger.h"
#include <openssl/sha.h>
#include <openssl/rand.h>
#include <sstream>
#include <iomanip>
#include <random>
#include <ctime>
#include <cstring>

namespace chat {
namespace auth {

AuthServiceImpl::AuthServiceImpl(chat::common::DatabaseManager* db_mgr, SessionManager* session_mgr)
    : db_mgr_(db_mgr)
    , session_mgr_(session_mgr) {
}

std::string AuthServiceImpl::generateSalt() {
    unsigned char salt[16];
    RAND_bytes(salt, sizeof(salt));
    
    std::ostringstream oss;
    oss << std::hex;
    for (int i = 0; i < 16; ++i) {
        oss << std::setw(2) << std::setfill('0') << static_cast<int>(salt[i]);
    }
    return oss.str();
}

std::string AuthServiceImpl::hashPassword(const std::string& password, const std::string& salt) {
    std::string data = password + salt;
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, data.c_str(), data.length());
    SHA256_Final(hash, &sha256);
    
    std::ostringstream oss;
    oss << std::hex;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
        oss << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return oss.str();
}

std::string AuthServiceImpl::generateToken(const std::string& username) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    std::ostringstream oss;
    oss << username << "_";
    oss << std::hex;
    for (int i = 0; i < 32; ++i) {
        oss << dis(gen);
    }
    return oss.str();
}

grpc::Status AuthServiceImpl::Register(grpc::ServerContext* context,
                                        const chat::auth::RegisterRequest* request,
                                        chat::auth::RegisterResponse* response) {
    LOG_INFO("Register request: " + request->username());
    
    // 验证输入
    if (request->username().empty() || request->password().empty()) {
        response->set_success(false);
        response->set_message("Username and password cannot be empty");
        return grpc::Status::OK;
    }
    
    if (request->username().length() < 3 || request->username().length() > 20) {
        response->set_success(false);
        response->set_message("Username must be between 3 and 20 characters");
        return grpc::Status::OK;
    }
    
    if (request->password().length() < 6) {
        response->set_success(false);
        response->set_message("Password must be at least 6 characters");
        return grpc::Status::OK;
    }
    
    // 检查用户名是否已存在
    if (db_mgr_->userExists(request->username())) {
        response->set_success(false);
        response->set_message("Username already exists");
        return grpc::Status::OK;
    }
    
    // 生成用户ID
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    std::ostringstream user_id_oss;
    user_id_oss << "user_";
    user_id_oss << std::hex;
    for (int i = 0; i < 32; ++i) {
        user_id_oss << dis(gen);
    }
    std::string user_id = user_id_oss.str();
    
    // 生成salt和密码哈希
    std::string salt = generateSalt();
    std::string password_hash = hashPassword(request->password(), salt);
    
    // 保存到数据库
    if (!db_mgr_->saveUser(user_id, request->username(), password_hash, salt)) {
        LOG_ERROR("Failed to save user to database");
        response->set_success(false);
        response->set_message("Registration failed: database error");
        return grpc::Status::OK;
    }
    
    response->set_success(true);
    response->set_message("Registration successful");
    response->set_user_id(user_id);
    
    LOG_INFO("User registered successfully: " + request->username());
    return grpc::Status::OK;
}

grpc::Status AuthServiceImpl::Login(grpc::ServerContext* context,
                                    const chat::auth::LoginRequest* request,
                                    chat::auth::LoginResponse* response) {
    LOG_INFO("Login request: " + request->username());
    
    // 验证输入
    if (request->username().empty() || request->password().empty()) {
        response->set_success(false);
        response->set_message("Username and password cannot be empty");
        return grpc::Status::OK;
    }
    
    // 从数据库查询用户
    std::string user_id, password_hash, salt;
    if (!db_mgr_->loadUser(request->username(), user_id, password_hash, salt)) {
        LOG_WARN("Login failed: user not found - " + request->username());
        response->set_success(false);
        response->set_message("Invalid username or password");
        return grpc::Status::OK;
    }
    
    // 验证密码
    std::string input_hash = hashPassword(request->password(), salt);
    if (input_hash != password_hash) {
        LOG_WARN("Login failed: invalid password - " + request->username());
        response->set_success(false);
        response->set_message("Invalid username or password");
        return grpc::Status::OK;
    }
    
    // 生成Token
    std::string token = generateToken(request->username());
    
    // 保存Session到Redis（7天有效期）
    if (!session_mgr_->createSession(token, request->username(), 7 * 24 * 3600)) {
        LOG_ERROR("Failed to create session for user: " + request->username());
        response->set_success(false);
        response->set_message("Login failed: session creation error");
        return grpc::Status::OK;
    }
    
    // 更新最后登录时间
    db_mgr_->updateUserLastLogin(request->username(), time(nullptr));
    
    response->set_success(true);
    response->set_message("Login successful");
    response->set_token(token);
    response->set_user_id(user_id);
    response->set_username(request->username());
    
    LOG_INFO("User logged in successfully: " + request->username());
    return grpc::Status::OK;
}

grpc::Status AuthServiceImpl::Logout(grpc::ServerContext* context,
                                      const chat::auth::LogoutRequest* request,
                                      chat::auth::LogoutResponse* response) {
    LOG_INFO("Logout request: " + request->username());
    
    // 删除Session
    session_mgr_->deleteSession(request->token());
    
    response->set_success(true);
    response->set_message("Logout successful");
    
    return grpc::Status::OK;
}

grpc::Status AuthServiceImpl::ValidateToken(grpc::ServerContext* context,
                                            const chat::auth::ValidateTokenRequest* request,
                                            chat::auth::ValidateTokenResponse* response) {
    if (request->token().empty()) {
        response->set_valid(false);
        return grpc::Status::OK;
    }
    
    std::string username;
    if (session_mgr_->validateSession(request->token(), username)) {
        // 从数据库获取用户ID
        std::string user_id, password_hash, salt;
        if (db_mgr_->loadUser(username, user_id, password_hash, salt)) {
            response->set_valid(true);
            response->set_username(username);
            response->set_user_id(user_id);
        } else {
            response->set_valid(false);
        }
    } else {
        response->set_valid(false);
    }
    
    return grpc::Status::OK;
}

} // namespace auth
} // namespace chat

