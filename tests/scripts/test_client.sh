#!/bin/bash

# 客户端测试脚本
# 用于测试Gateway Service的TCP连接和消息处理

set -e

GATEWAY_HOST=${GATEWAY_HOST:-localhost}
GATEWAY_PORT=${GATEWAY_PORT:-8888}

echo "=== Client Connection Test ==="
echo "Connecting to $GATEWAY_HOST:$GATEWAY_PORT"
echo ""

# 测试TCP连接
test_tcp_connection() {
    echo -n "Testing TCP connection... "
    
    if timeout 2 bash -c "echo > /dev/tcp/$GATEWAY_HOST/$GATEWAY_PORT" 2>/dev/null; then
        echo "PASSED"
        return 0
    else
        echo "FAILED"
        return 1
    fi
}

# 使用nc发送测试消息
test_message_send() {
    echo -n "Testing message send... "
    
    # 这里需要实现实际的协议消息发送
    # 目前只是测试连接
    if nc -w 2 $GATEWAY_HOST $GATEWAY_PORT < /dev/null 2>/dev/null; then
        echo "PASSED (connection established)"
        return 0
    else
        echo "FAILED"
        return 1
    fi
}

# 运行测试
test_tcp_connection
test_message_send

echo ""
echo "Note: Full message protocol testing requires a proper client implementation"

