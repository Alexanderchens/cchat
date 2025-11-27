#!/bin/bash

# 消息流程测试脚本
# 使用netcat和简单的TCP通信测试消息发送和接收

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 配置
GATEWAY_HOST="localhost"
GATEWAY_PORT=8888
TEST_USER1="testuser1"
TEST_USER2="testuser2"
TEST_PASSWORD="testpass123"

# 工具函数
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

# 检查服务是否运行
check_gateway() {
    if ! nc -z "$GATEWAY_HOST" "$GATEWAY_PORT" 2>/dev/null; then
        log_error "Gateway service is not running on $GATEWAY_HOST:$GATEWAY_PORT"
        log_info "Please start the gateway service first:"
        log_info "  cd build/bin && ./gateway_service"
        exit 1
    fi
    log_success "Gateway service is running"
}

# 发送TCP消息（简化版，实际应该使用Message序列化）
send_tcp_message() {
    local message="$1"
    echo -n "$message" | nc "$GATEWAY_HOST" "$GATEWAY_PORT" -w 1 || return 1
}

# 主测试函数
main() {
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  Message Flow Test${NC}"
    echo -e "${GREEN}========================================${NC}"
    
    # 检查Gateway服务
    check_gateway
    
    log_info "This is a simplified test script."
    log_info "For full message flow testing, please use the chat_client:"
    log_info ""
    log_info "  Terminal 1:"
    log_info "    ./build/bin/chat_client --server localhost --port 8888"
    log_info "    /register $TEST_USER1 $TEST_PASSWORD"
    log_info "    /login $TEST_USER1 $TEST_PASSWORD"
    log_info ""
    log_info "  Terminal 2:"
    log_info "    ./build/bin/chat_client --server localhost --port 8888"
    log_info "    /register $TEST_USER2 $TEST_PASSWORD"
    log_info "    /login $TEST_USER2 $TEST_PASSWORD"
    log_info ""
    log_info "  Then send messages between users:"
    log_info "    Terminal 1: /msg $TEST_USER2 Hello!"
    log_info "    Terminal 2: (should receive the message)"
    log_info ""
    
    log_success "Test script completed"
    log_info "Please use the chat_client for actual message flow testing"
}

# 运行主函数
main

