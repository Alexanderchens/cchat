#!/bin/bash

# 检查服务状态脚本

echo "=== Checking Services Status ==="
echo ""

# 检查MySQL
echo -n "MySQL: "
if mysqladmin ping -h localhost --silent 2>/dev/null; then
    echo "✓ Running"
    mysql -u root -e "SELECT VERSION();" 2>/dev/null | grep -v "VERSION"
else
    echo "✗ Not running"
    echo "  Start with: brew services start mysql"
fi

# 检查Redis
echo -n "Redis: "
if redis-cli ping 2>/dev/null | grep -q PONG; then
    echo "✓ Running"
    redis-cli INFO server | grep redis_version | cut -d: -f2
else
    echo "✗ Not running"
    echo "  Start with: brew services start redis"
fi

# 检查数据库
echo -n "Database 'chatdb': "
if mysql -u root -e "USE chatdb;" 2>/dev/null; then
    echo "✓ Exists"
    TABLE_COUNT=$(mysql -u root chatdb -e "SHOW TABLES;" 2>/dev/null | wc -l)
    echo "  Tables: $((TABLE_COUNT - 1))"
else
    echo "✗ Not found"
    echo "  Create with: mysql -u root < infrastructure/mysql/init.sql"
fi

echo ""
echo "=== Service Ports ==="
echo "MySQL: $(lsof -i :3306 2>/dev/null | grep LISTEN | wc -l | xargs) instance(s)"
echo "Redis: $(lsof -i :6379 2>/dev/null | grep LISTEN | wc -l | xargs) instance(s)"

