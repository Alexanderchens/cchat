-- 创建数据库（如果不存在）
CREATE DATABASE IF NOT EXISTS chatdb CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

USE chatdb;

-- 用户表
CREATE TABLE IF NOT EXISTS users (
    user_id VARCHAR(64) PRIMARY KEY,
    username VARCHAR(50) UNIQUE NOT NULL,
    password_hash VARCHAR(128) NOT NULL,
    salt VARCHAR(32) NOT NULL,
    created_at BIGINT NOT NULL,
    last_login BIGINT,
    is_online TINYINT DEFAULT 0,
    status VARCHAR(20) DEFAULT 'active',
    INDEX idx_username (username),
    INDEX idx_online (is_online)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 消息表
CREATE TABLE IF NOT EXISTS messages (
    message_id VARCHAR(64) PRIMARY KEY,
    message_type INT NOT NULL,
    from_user VARCHAR(50) NOT NULL,
    to_user VARCHAR(50),
    group_id VARCHAR(64),
    content TEXT NOT NULL,
    timestamp BIGINT NOT NULL,
    is_read TINYINT DEFAULT 0,
    INDEX idx_messages_from_to (from_user, to_user, timestamp),
    INDEX idx_messages_group (group_id, timestamp),
    INDEX idx_messages_timestamp (timestamp),
    INDEX idx_messages_from_user (from_user),
    CHECK ((to_user IS NOT NULL AND group_id IS NULL) OR 
           (to_user IS NULL AND group_id IS NOT NULL))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 群组表（使用反引号避免关键字冲突）
CREATE TABLE IF NOT EXISTS `groups` (
    group_id VARCHAR(64) PRIMARY KEY,
    group_name VARCHAR(100) NOT NULL,
    creator VARCHAR(50) NOT NULL,
    description TEXT,
    created_at BIGINT NOT NULL,
    max_members INT DEFAULT 100,
    INDEX idx_groups_creator (creator),
    INDEX idx_groups_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 群组成员表
CREATE TABLE IF NOT EXISTS group_members (
    group_id VARCHAR(64) NOT NULL,
    username VARCHAR(50) NOT NULL,
    joined_at BIGINT NOT NULL,
    role VARCHAR(20) DEFAULT 'member',
    PRIMARY KEY (group_id, username),
    INDEX idx_group_members_group (group_id),
    INDEX idx_group_members_user (username),
    FOREIGN KEY (group_id) REFERENCES `groups`(group_id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

