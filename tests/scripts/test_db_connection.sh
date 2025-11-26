#!/bin/bash

# 测试数据库连接脚本

echo "=== Testing Database Connection ==="
echo ""

# 测试MySQL连接
echo "Testing MySQL connection..."
if mysql -u root -e "SELECT 1 AS test;" chatdb 2>/dev/null; then
    echo "✓ MySQL connection successful"
    
    # 测试表是否存在
    TABLES=$(mysql -u root chatdb -e "SHOW TABLES;" 2>/dev/null | tail -n +2)
    if [ -n "$TABLES" ]; then
        echo "✓ Tables found:"
        echo "$TABLES" | sed 's/^/  - /'
    else
        echo "⚠ No tables found"
    fi
else
    echo "✗ MySQL connection failed"
    exit 1
fi

echo ""
echo "Testing Redis connection..."
if redis-cli ping 2>/dev/null | grep -q PONG; then
    echo "✓ Redis connection successful"
    
    # 测试基本操作
    redis-cli SET test_db_connection "success" >/dev/null 2>&1
    VALUE=$(redis-cli GET test_db_connection 2>/dev/null)
    if [ "$VALUE" = "success" ]; then
        echo "✓ Redis read/write test successful"
        redis-cli DEL test_db_connection >/dev/null 2>&1
    else
        echo "⚠ Redis read/write test failed"
    fi
else
    echo "✗ Redis connection failed"
    exit 1
fi

echo ""
echo "=== All Connection Tests Passed ==="

