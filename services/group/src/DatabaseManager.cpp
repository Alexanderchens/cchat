#include "../include/DatabaseManager.h"
#include "Logger.h"
#include <mysql/mysql.h>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <cstring>
#include <sstream>
#include <memory>

namespace chat {
namespace group {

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
    
    LOG_INFO("Group Database initialized successfully");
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

bool DatabaseManager::saveGroup(const std::string& group_id, const std::string& group_name,
                               const std::string& creator, const std::string& description,
                               int64_t created_at) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    char escaped_desc[description.length() * 2 + 1];
    mysql_real_escape_string(conn, escaped_desc, description.c_str(), description.length());
    
    std::ostringstream query;
    query << "INSERT INTO `groups` (group_id, group_name, creator, description, created_at) "
          << "VALUES ('" << group_id << "', '" << group_name << "', '"
          << creator << "', '" << escaped_desc << "', " << created_at << ")";
    
    bool success = (mysql_query(conn, query.str().c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to save group: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
}

std::shared_ptr<GroupInfoData> DatabaseManager::loadGroup(const std::string& group_id) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return nullptr;
    }
    
    std::string query = "SELECT group_id, group_name, creator, description, created_at, max_members "
                       "FROM `groups` WHERE group_id='" + group_id + "'";
    
    if (mysql_query(conn, query.c_str()) != 0) {
        LOG_ERROR("Failed to load group: " + std::string(mysql_error(conn)));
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
    auto group_info = std::make_shared<GroupInfoData>();
    group_info->group_id = row[0] ? row[0] : "";
    group_info->group_name = row[1] ? row[1] : "";
    group_info->creator = row[2] ? row[2] : "";
    group_info->description = row[3] ? row[3] : "";
    group_info->created_at = std::stoll(row[4] ? row[4] : "0");
    group_info->max_members = std::stoi(row[5] ? row[5] : "100");
    
    mysql_free_result(result);
    releaseConnection(conn);
    return group_info;
}

bool DatabaseManager::deleteGroup(const std::string& group_id) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::string query = "DELETE FROM `groups` WHERE group_id='" + group_id + "'";
    bool success = (mysql_query(conn, query.c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to delete group: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
}

bool DatabaseManager::addGroupMember(const std::string& group_id, const std::string& username,
                                    const std::string& role, int64_t joined_at) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::ostringstream query;
    query << "INSERT INTO group_members (group_id, username, joined_at, role) "
          << "VALUES ('" << group_id << "', '" << username << "', "
          << joined_at << ", '" << role << "')";
    
    bool success = (mysql_query(conn, query.str().c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to add group member: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
}

bool DatabaseManager::removeGroupMember(const std::string& group_id, const std::string& username) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::string query = "DELETE FROM group_members WHERE group_id='" + group_id +
                       "' AND username='" + username + "'";
    bool success = (mysql_query(conn, query.c_str()) == 0);
    if (!success) {
        LOG_ERROR("Failed to remove group member: " + std::string(mysql_error(conn)));
    }
    
    releaseConnection(conn);
    return success;
}

bool DatabaseManager::isGroupMember(const std::string& group_id, const std::string& username) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return false;
    }
    
    std::string query = "SELECT COUNT(*) FROM group_members WHERE group_id='" + group_id +
                       "' AND username='" + username + "'";
    
    if (mysql_query(conn, query.c_str()) != 0) {
        releaseConnection(conn);
        return false;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        releaseConnection(conn);
        return false;
    }
    
    MYSQL_ROW row = mysql_fetch_row(result);
    int count = std::stoi(row[0] ? row[0] : "0");
    
    mysql_free_result(result);
    releaseConnection(conn);
    return count > 0;
}

int DatabaseManager::getGroupMemberCount(const std::string& group_id) {
    MYSQL* conn = getConnection();
    if (!conn) {
        return 0;
    }
    
    std::string query = "SELECT COUNT(*) FROM group_members WHERE group_id='" + group_id + "'";
    
    if (mysql_query(conn, query.c_str()) != 0) {
        releaseConnection(conn);
        return 0;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        releaseConnection(conn);
        return 0;
    }
    
    MYSQL_ROW row = mysql_fetch_row(result);
    int count = std::stoi(row[0] ? row[0] : "0");
    
    mysql_free_result(result);
    releaseConnection(conn);
    return count;
}

std::vector<GroupMemberData> DatabaseManager::loadGroupMembers(const std::string& group_id) {
    std::vector<GroupMemberData> members;
    MYSQL* conn = getConnection();
    if (!conn) {
        return members;
    }
    
    std::string query = "SELECT username, role, joined_at FROM group_members "
                       "WHERE group_id='" + group_id + "' ORDER BY joined_at";
    
    if (mysql_query(conn, query.c_str()) != 0) {
        releaseConnection(conn);
        return members;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        releaseConnection(conn);
        return members;
    }
    
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        GroupMemberData member;
        member.username = row[0] ? row[0] : "";
        member.role = row[1] ? row[1] : "";
        member.joined_at = std::stoll(row[2] ? row[2] : "0");
        members.push_back(member);
    }
    
    mysql_free_result(result);
    releaseConnection(conn);
    return members;
}

std::vector<UserGroupInfoData> DatabaseManager::loadUserGroups(const std::string& username) {
    std::vector<UserGroupInfoData> groups;
    MYSQL* conn = getConnection();
    if (!conn) {
        return groups;
    }
    
    std::string query = "SELECT g.group_id, g.group_name, gm.joined_at "
                       "FROM `groups` g JOIN group_members gm ON g.group_id = gm.group_id "
                       "WHERE gm.username='" + username + "' ORDER BY gm.joined_at DESC";
    
    if (mysql_query(conn, query.c_str()) != 0) {
        releaseConnection(conn);
        return groups;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        releaseConnection(conn);
        return groups;
    }
    
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        UserGroupInfoData info;
        info.group_id = row[0] ? row[0] : "";
        info.group_name = row[1] ? row[1] : "";
        info.joined_at = std::stoll(row[2] ? row[2] : "0");
        groups.push_back(info);
    }
    
    mysql_free_result(result);
    releaseConnection(conn);
    return groups;
}

} // namespace group
} // namespace chat

