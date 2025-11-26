#include "DatabaseManager.h"
#include "Logger.h"
#include "Message.h"
#include <mysql/mysql.h>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <ctime>
#include <cstring>
#include <sstream>

namespace chat {
namespace message {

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
    
    LOG_INFO("Message Database initialized successfully");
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

bool DatabaseManager::saveMessage(const std::string& message_id, int message_type,
                                  const std::string& from_user, const std::string& to_user,
                                  const std::string& group_id, const std::string& content,
                                  int64_t timestamp) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    // 转义字符串
    char escaped_content[content.length() * 2 + 1];
    mysql_real_escape_string(conn, escaped_content, content.c_str(), content.length());
    
    // 构建SQL查询
    std::ostringstream query;
    query << "INSERT INTO messages (message_id, message_type, from_user, to_user, "
          << "group_id, content, timestamp) VALUES ('"
          << message_id << "', " << message_type << ", '"
          << from_user << "', ";
    
    if (to_user.empty()) {
        query << "NULL, ";
    } else {
        query << "'" << to_user << "', ";
    }
    
    if (group_id.empty()) {
        query << "NULL, ";
    } else {
        query << "'" << group_id << "', ";
    }
    
    query << "'" << escaped_content << "', " << timestamp << ")";
    
    std::string query_str = query.str();
    
    bool success = (mysql_query(conn, query_str.c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to save message: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
}

std::vector<chat::common::Message> DatabaseManager::loadMessageHistory(
    const std::string& from_user, const std::string& to_user, int limit) {
    
    std::vector<chat::common::Message> messages;
    MYSQL* conn = getConnection();
    if (!conn) {
        return messages;
    }
    
    std::string query = "SELECT message_id, message_type, from_user, to_user, content, timestamp "
                       "FROM messages WHERE "
                       "((from_user='" + from_user + "' AND to_user='" + to_user + "') OR "
                       "(from_user='" + to_user + "' AND to_user='" + from_user + "')) "
                       "ORDER BY timestamp DESC LIMIT " + std::to_string(limit);
    
    if (mysql_query(conn, query.c_str()) != 0) {
        LOG_ERROR("Failed to load message history: " + std::string(mysql_error(conn)));
        releaseConnection(conn);
        return messages;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        releaseConnection(conn);
        return messages;
    }
    
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        chat::common::Message msg;
        msg.setMessageId(row[0] ? row[0] : "");
        int msg_type = std::stoi(row[1] ? row[1] : "0");
        msg.setType(static_cast<chat::common::MessageType>(msg_type));
        msg.setFrom(row[2] ? row[2] : "");
        msg.setTo(row[3] ? row[3] : "");
        msg.setContent(row[4] ? row[4] : "");
        msg.setTimestamp(std::stoll(row[5] ? row[5] : "0"));
        messages.push_back(msg);
    }
    
    mysql_free_result(result);
    releaseConnection(conn);
    return messages;
}

std::vector<chat::common::Message> DatabaseManager::loadGroupMessageHistory(
    const std::string& group_id, int limit) {
    
    std::vector<chat::common::Message> messages;
    MYSQL* conn = getConnection();
    if (!conn) {
        return messages;
    }
    
    std::string query = "SELECT message_id, message_type, from_user, group_id, content, timestamp "
                       "FROM messages WHERE group_id='" + group_id + "' "
                       "ORDER BY timestamp DESC LIMIT " + std::to_string(limit);
    
    if (mysql_query(conn, query.c_str()) != 0) {
        LOG_ERROR("Failed to load group message history: " + std::string(mysql_error(conn)));
        releaseConnection(conn);
        return messages;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        releaseConnection(conn);
        return messages;
    }
    
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        chat::common::Message msg;
        msg.setMessageId(row[0] ? row[0] : "");
        int msg_type = std::stoi(row[1] ? row[1] : "0");
        msg.setType(static_cast<chat::common::MessageType>(msg_type));
        msg.setFrom(row[2] ? row[2] : "");
        msg.setTo(row[3] ? row[3] : ""); // group_id放在to字段
        msg.setContent(row[4] ? row[4] : "");
        msg.setTimestamp(std::stoll(row[5] ? row[5] : "0"));
        messages.push_back(msg);
    }
    
    mysql_free_result(result);
    releaseConnection(conn);
    return messages;
}

} // namespace message
} // namespace chat

