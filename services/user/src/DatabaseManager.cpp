#include "../include/DatabaseManager.h"
#include "Logger.h"
#include <mysql/mysql.h>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <cstring>
#include <sstream>
#include <ctime>

namespace chat {
namespace user {

DatabaseManager::DatabaseManager(const std::string& host, int port,
                                 const std::string& database,
                                 const std::string& user, const std::string& password)
    : host_(host)
    , port_(port)
    , database_(database)
    , user_(user)
    , password_(password)
    , pool_size_(10) {
}

DatabaseManager::~DatabaseManager() {
    close();
}

bool DatabaseManager::initialize() {
    // 创建连接池
    for (int i = 0; i < pool_size_; ++i) {
        MYSQL* conn = createConnection();
        if (!conn) {
            LOG_ERROR("Failed to create database connection");
            return false;
        }
        connection_pool_.push(conn);
    }
    
    LOG_INFO("User Database initialized successfully");
    return true;
}

void DatabaseManager::close() {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    while (!connection_pool_.empty()) {
        MYSQL* conn = connection_pool_.front();
        connection_pool_.pop();
        closeConnection(conn);
    }
}

MYSQL* DatabaseManager::createConnection() {
    MYSQL* conn = mysql_init(nullptr);
    if (!conn) {
        return nullptr;
    }
    
    if (!mysql_real_connect(conn, host_.c_str(), user_.c_str(), password_.c_str(),
                            database_.c_str(), port_, nullptr, 0)) {
        LOG_ERROR("Failed to connect to MySQL: " + std::string(mysql_error(conn)));
        mysql_close(conn);
        return nullptr;
    }
    
    return conn;
}

void DatabaseManager::closeConnection(MYSQL* conn) {
    if (conn) {
        mysql_close(conn);
    }
}

MYSQL* DatabaseManager::getConnection() {
    std::unique_lock<std::mutex> lock(pool_mutex_);
    pool_condition_.wait(lock, [this] { return !connection_pool_.empty(); });
    
    MYSQL* conn = connection_pool_.front();
    connection_pool_.pop();
    return conn;
}

void DatabaseManager::releaseConnection(MYSQL* conn) {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    connection_pool_.push(conn);
    pool_condition_.notify_one();
}

std::shared_ptr<UserInfoData> DatabaseManager::getUserInfo(const std::string& username) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return nullptr;
    }
    
    std::string query = "SELECT user_id, username, is_online, created_at, last_login "
                       "FROM users WHERE username='" + username + "'";
    
    if (mysql_query(conn, query.c_str()) != 0) {
        LOG_ERROR("Failed to query user: " + std::string(mysql_error(conn)));
        releaseConnection(conn);
        return nullptr;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result || mysql_num_rows(result) == 0) {
        if (result) mysql_free_result(result);
        releaseConnection(conn);
        return nullptr;
    }
    
    MYSQL_ROW row = mysql_fetch_row(result);
    auto user_info = std::make_shared<UserInfoData>();
    user_info->user_id = row[0] ? row[0] : "";
    user_info->username = row[1] ? row[1] : "";
    user_info->is_online = (row[2] && atoi(row[2]) == 1);
    user_info->created_at = row[3] ? std::stoll(row[3]) : 0;
    user_info->last_login = row[4] ? std::stoll(row[4]) : 0;
    
    mysql_free_result(result);
    releaseConnection(conn);
    return user_info;
}

std::shared_ptr<UserInfoData> DatabaseManager::getUserInfoById(const std::string& user_id) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return nullptr;
    }
    
    std::string query = "SELECT user_id, username, is_online, created_at, last_login "
                       "FROM users WHERE user_id='" + user_id + "'";
    
    if (mysql_query(conn, query.c_str()) != 0) {
        LOG_ERROR("Failed to query user: " + std::string(mysql_error(conn)));
        releaseConnection(conn);
        return nullptr;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result || mysql_num_rows(result) == 0) {
        if (result) mysql_free_result(result);
        releaseConnection(conn);
        return nullptr;
    }
    
    MYSQL_ROW row = mysql_fetch_row(result);
    auto user_info = std::make_shared<UserInfoData>();
    user_info->user_id = row[0] ? row[0] : "";
    user_info->username = row[1] ? row[1] : "";
    user_info->is_online = (row[2] && atoi(row[2]) == 1);
    user_info->created_at = row[3] ? std::stoll(row[3]) : 0;
    user_info->last_login = row[4] ? std::stoll(row[4]) : 0;
    
    mysql_free_result(result);
    releaseConnection(conn);
    return user_info;
}

bool DatabaseManager::updateUserInfo(const std::string& username, const std::map<std::string, std::string>& fields) {
    if (fields.empty()) {
        return false;
    }
    
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::ostringstream oss;
    oss << "UPDATE users SET ";
    bool first = true;
    for (const auto& pair : fields) {
        if (!first) oss << ", ";
        oss << pair.first << "='" << pair.second << "'";
        first = false;
    }
    oss << " WHERE username='" << username << "'";
    
    bool success = (mysql_query(conn, oss.str().c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to update user info: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
}

bool DatabaseManager::updateUserStatus(const std::string& username, bool is_online) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::string query = "UPDATE users SET is_online=" + std::to_string(is_online ? 1 : 0) +
                       " WHERE username='" + username + "'";
    
    bool success = (mysql_query(conn, query.c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to update user status: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
}

} // namespace user
} // namespace chat

