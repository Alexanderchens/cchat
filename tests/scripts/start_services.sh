#!/bin/bash

# 启动所有服务的便捷脚本

set -e

echo "=== Starting Services ==="
echo ""

# 检查并启动MySQL
echo -n "MySQL: "
if mysqladmin ping -h localhost --silent 2>/dev/null; then
    echo "✓ Already running"
else
    echo "Starting..."
    brew services start mysql
    sleep 3
    if mysqladmin ping -h localhost --silent 2>/dev/null; then
        echo "✓ Started successfully"
    else
        echo "✗ Failed to start"
        exit 1
    fi
fi

# 检查并启动Redis
echo -n "Redis: "
if redis-cli ping 2>/dev/null | grep -q PONG; then
    echo "✓ Already running"
else
    echo "Starting..."
    brew services start redis
    sleep 2
    if redis-cli ping 2>/dev/null | grep -q PONG; then
        echo "✓ Started successfully"
    else
        echo "✗ Failed to start"
        exit 1
    fi
fi

# 检查数据库
echo -n "Database 'chatdb': "
if mysql -u root -e "USE chatdb;" 2>/dev/null; then
    echo "✓ Exists"
else
    echo "Creating..."
    mysql -u root -e "CREATE DATABASE IF NOT EXISTS chatdb CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;" 2>/dev/null
    mysql -u root chatdb < "$(dirname "$0")/../../infrastructure/mysql/init.sql" 2>/dev/null
    echo "✓ Created"
fi

echo ""
echo "=== Services Ready ==="
echo "MySQL: localhost:3306"
echo "Redis: localhost:6379"
echo "Database: chatdb"

