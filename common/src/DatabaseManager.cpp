#include "DatabaseManager.h"
#include "Logger.h"
#ifdef HAVE_MYSQL
#include <mysql/mysql.h>
#else
// MySQL不可用时使用占位符
typedef void MYSQL;
#endif
#include <stdexcept>
#include <ctime>

namespace chat {
namespace common {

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
#ifdef HAVE_MYSQL
    // 创建连接池
    for (int i = 0; i < pool_size_; ++i) {
        MYSQL* conn = createConnection();
        if (!conn) {
            LOG_ERROR("Failed to create database connection");
            return false;
        }
        connection_pool_.push(conn);
    }
    
    // 创建表
    if (!createTables()) {
        LOG_ERROR("Failed to create database tables");
        return false;
    }
    
    LOG_INFO("Database initialized successfully");
    return true;
#else
    LOG_WARN("MySQL support not compiled in, DatabaseManager disabled");
    return false;
#endif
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
#ifdef HAVE_MYSQL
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
#else
    LOG_ERROR("MySQL support not compiled in");
    return nullptr;
#endif
}

void DatabaseManager::closeConnection(MYSQL* conn) {
#ifdef HAVE_MYSQL
    if (conn) {
        mysql_close(conn);
    }
#endif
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

bool DatabaseManager::createTables() {
#ifdef HAVE_MYSQL
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    const char* create_users_table = R"(
        CREATE TABLE IF NOT EXISTS users (
            user_id VARCHAR(64) PRIMARY KEY,
            username VARCHAR(50) UNIQUE NOT NULL,
            password_hash VARCHAR(128) NOT NULL,
            salt VARCHAR(32) NOT NULL,
            created_at BIGINT NOT NULL,
            last_login BIGINT,
            is_online TINYINT DEFAULT 0,
            status VARCHAR(20) DEFAULT 'active'
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
    )";
    
    if (mysql_query(conn, create_users_table) != 0) {
        LOG_ERROR("Failed to create users table: " + std::string(mysql_error(conn)));
        releaseConnection(conn);
        return false;
    }
    
    releaseConnection(conn);
    return true;
#else
    LOG_ERROR("MySQL support not compiled in");
    return false;
#endif
}

bool DatabaseManager::saveUser(const std::string& user_id, const std::string& username,
                               const std::string& password_hash, const std::string& salt) {
#ifdef HAVE_MYSQL
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::string query = "INSERT INTO users (user_id, username, password_hash, salt, created_at) "
                       "VALUES ('" + user_id + "', '" + username + "', '" + 
                       password_hash + "', '" + salt + "', " + 
                       std::to_string(time(nullptr)) + ")";
    
    bool success = (mysql_query(conn, query.c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to save user: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
#else
    return false;
#endif
}

bool DatabaseManager::loadUser(const std::string& username, std::string& user_id,
                              std::string& password_hash, std::string& salt) {
#ifdef HAVE_MYSQL
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::string query = "SELECT user_id, password_hash, salt FROM users WHERE username='" + 
                       username + "'";
    
    if (mysql_query(conn, query.c_str()) != 0) {
        LOG_ERROR("Failed to load user: " + std::string(mysql_error(conn)));
        releaseConnection(conn);
        return false;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result || mysql_num_rows(result) == 0) {
        if (result) mysql_free_result(result);
        releaseConnection(conn);
        return false;
    }
    
    MYSQL_ROW row = mysql_fetch_row(result);
    user_id = row[0] ? row[0] : "";
    password_hash = row[1] ? row[1] : "";
    salt = row[2] ? row[2] : "";
    
    mysql_free_result(result);
    releaseConnection(conn);
    return true;
#else
    return false;
#endif
}

bool DatabaseManager::userExists(const std::string& username) {
    std::string user_id, password_hash, salt;
    return loadUser(username, user_id, password_hash, salt);
}

bool DatabaseManager::updateUserLastLogin(const std::string& username, int64_t login_time) {
#ifdef HAVE_MYSQL
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::string query = "UPDATE users SET last_login=" + std::to_string(login_time) +
                       ", is_online=1 WHERE username='" + username + "'";
    
    bool success = (mysql_query(conn, query.c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to update last login: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
#else
    return false;
#endif
}

} // namespace common
} // namespace chat

