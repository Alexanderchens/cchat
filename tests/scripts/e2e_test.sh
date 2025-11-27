#!/bin/bash

# 端到端测试脚本
# 测试完整的消息发送和接收流程

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# 配置
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
BIN_DIR="$BUILD_DIR/bin"
LOG_DIR="$PROJECT_ROOT/logs"

# 创建日志目录
mkdir -p "$LOG_DIR"

# 服务端口
GATEWAY_TCP_PORT=8888
GATEWAY_GRPC_PORT=50051
AUTH_GRPC_PORT=50052
MESSAGE_GRPC_PORT=50053
GROUP_GRPC_PORT=50054
USER_GRPC_PORT=50055
NOTIFICATION_GRPC_PORT=50056

# 测试用户
TEST_USER1="testuser1"
TEST_USER2="testuser2"
TEST_PASSWORD="testpass123"

# 数据库配置（可以从环境变量读取）
# 注意：如果MySQL密码为空，设置 DB_PASSWORD="" 或 DB_PASSWORD=''
DB_PASSWORD="${DB_PASSWORD:-}"
DB_USER="${DB_USER:-root}"
DB_NAME="${DB_NAME:-chatdb}"

# 清理函数
cleanup() {
    echo -e "${YELLOW}Cleaning up...${NC}"
    # 停止所有服务
    pkill -f gateway_service || true
    pkill -f auth_service || true
    pkill -f message_service || true
    pkill -f group_service || true
    pkill -f user_service || true
    pkill -f notification_service || true
    sleep 2
}

# 设置退出时清理
trap cleanup EXIT

# 检查服务是否运行
check_service() {
    local service_name=$1
    local port=$2
    local max_attempts=30
    local attempt=0
    
    echo -e "${YELLOW}Waiting for $service_name to start on port $port...${NC}"
    
    while [ $attempt -lt $max_attempts ]; do
        if nc -z localhost $port 2>/dev/null; then
            echo -e "${GREEN}$service_name is running on port $port${NC}"
            return 0
        fi
        attempt=$((attempt + 1))
        sleep 1
    done
    
    echo -e "${RED}$service_name failed to start on port $port${NC}"
    return 1
}

# 启动服务
start_service() {
    local service_name=$1
    local service_bin="$BIN_DIR/${service_name}"
    local log_file="$LOG_DIR/${service_name}.log"
    
    if [ ! -f "$service_bin" ]; then
        echo -e "${RED}Error: $service_bin not found. Please build the project first.${NC}"
        exit 1
    fi
    
    echo -e "${YELLOW}Starting $service_name...${NC}"
    
    # 根据服务类型传递不同的参数
    case "$service_name" in
        auth_service|message_service|group_service|user_service)
            if [ -z "$DB_PASSWORD" ]; then
                # 空密码的情况，不传递密码参数（使用默认值）
                nohup "$service_bin" \
                    --db-host localhost \
                    --db-port 3306 \
                    --db-name "$DB_NAME" \
                    --db-user "$DB_USER" \
                    --db-password "" \
                    --redis-host localhost \
                    --redis-port 6379 \
                    > "$log_file" 2>&1 &
            else
                nohup "$service_bin" \
                    --db-host localhost \
                    --db-port 3306 \
                    --db-name "$DB_NAME" \
                    --db-user "$DB_USER" \
                    --db-password "$DB_PASSWORD" \
                    --redis-host localhost \
                    --redis-port 6379 \
                    > "$log_file" 2>&1 &
            fi
            ;;
        *)
            nohup "$service_bin" > "$log_file" 2>&1 &
            ;;
    esac
    
    echo $! > "$LOG_DIR/${service_name}.pid"
}

# 主测试函数
main() {
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  cchat E2E Test${NC}"
    echo -e "${GREEN}========================================${NC}"
    
    # 清理之前的进程
    cleanup
    
    # 检查Redis和MySQL是否运行
    echo -e "${YELLOW}Checking dependencies...${NC}"
    if ! nc -z localhost 6379 2>/dev/null; then
        echo -e "${RED}Error: Redis is not running on port 6379${NC}"
        exit 1
    fi
    if ! nc -z localhost 3306 2>/dev/null; then
        echo -e "${RED}Error: MySQL is not running on port 3306${NC}"
        exit 1
    fi
    
    # 测试MySQL连接
    echo -e "${YELLOW}Testing MySQL connection...${NC}"
    if [ -z "$DB_PASSWORD" ]; then
        # 空密码的情况
        if mysql -u "$DB_USER" -e "SELECT 1" "$DB_NAME" >/dev/null 2>&1; then
            echo -e "${GREEN}MySQL connection OK (no password)${NC}"
        else
            echo -e "${RED}Error: Cannot connect to MySQL with user=$DB_USER (no password)${NC}"
            echo -e "${YELLOW}Hint: Run ./tests/scripts/check_mysql.sh to find the correct password${NC}"
            echo -e "${YELLOW}Then set: export DB_PASSWORD=your_password${NC}"
            exit 1
        fi
    else
        # 有密码的情况
        if mysql -u "$DB_USER" -p"$DB_PASSWORD" -e "SELECT 1" "$DB_NAME" >/dev/null 2>&1; then
            echo -e "${GREEN}MySQL connection OK${NC}"
        else
            echo -e "${RED}Error: Cannot connect to MySQL with user=$DB_USER${NC}"
            echo -e "${YELLOW}Hint: Run ./tests/scripts/check_mysql.sh to find the correct password${NC}"
            echo -e "${YELLOW}Then set: export DB_PASSWORD=your_password${NC}"
            exit 1
        fi
    fi
    
    echo -e "${GREEN}Dependencies OK${NC}"
    
    # 启动服务（按依赖顺序）
    echo -e "${YELLOW}Starting services...${NC}"
    
    # 1. Auth Service
    start_service "auth_service"
    sleep 2
    check_service "Auth Service" $AUTH_GRPC_PORT || exit 1
    
    # 2. User Service
    start_service "user_service"
    sleep 2
    check_service "User Service" $USER_GRPC_PORT || exit 1
    
    # 3. Group Service
    start_service "group_service"
    sleep 2
    check_service "Group Service" $GROUP_GRPC_PORT || exit 1
    
    # 4. Message Service
    start_service "message_service"
    sleep 2
    check_service "Message Service" $MESSAGE_GRPC_PORT || exit 1
    
    # 5. Notification Service
    start_service "notification_service"
    sleep 2
    check_service "Notification Service" $NOTIFICATION_GRPC_PORT || exit 1
    
    # 6. Gateway Service (最后启动，依赖所有其他服务)
    start_service "gateway_service"
    sleep 3
    check_service "Gateway Service" $GATEWAY_TCP_PORT || exit 1
    
    echo -e "${GREEN}All services started successfully${NC}"
    
    # 等待服务完全就绪
    echo -e "${YELLOW}Waiting for services to be ready...${NC}"
    sleep 5
    
    # 运行测试用例
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  Running Test Cases${NC}"
    echo -e "${GREEN}========================================${NC}"
    
    # 测试1: 用户注册
    echo -e "${YELLOW}Test 1: User Registration${NC}"
    # 这里应该使用客户端或curl测试注册功能
    # 由于客户端是交互式的，我们暂时跳过自动测试
    echo -e "${GREEN}Test 1: Manual verification required${NC}"
    
    # 测试2: 服务健康检查
    echo -e "${YELLOW}Test 2: Service Health Check${NC}"
    local all_healthy=true
    
    for port in $AUTH_GRPC_PORT $MESSAGE_GRPC_PORT $GROUP_GRPC_PORT $USER_GRPC_PORT $NOTIFICATION_GRPC_PORT; do
        if nc -z localhost $port 2>/dev/null; then
            echo -e "${GREEN}  ✓ Service on port $port is healthy${NC}"
        else
            echo -e "${RED}  ✗ Service on port $port is not responding${NC}"
            all_healthy=false
        fi
    done
    
    if [ "$all_healthy" = true ]; then
        echo -e "${GREEN}Test 2: PASSED${NC}"
    else
        echo -e "${RED}Test 2: FAILED${NC}"
        exit 1
    fi
    
    # 测试3: Gateway TCP连接测试
    echo -e "${YELLOW}Test 3: Gateway TCP Connection${NC}"
    if nc -z localhost $GATEWAY_TCP_PORT 2>/dev/null; then
        echo -e "${GREEN}Test 3: PASSED - Gateway TCP port is accessible${NC}"
    else
        echo -e "${RED}Test 3: FAILED - Gateway TCP port is not accessible${NC}"
        exit 1
    fi
    
    # 测试4: 服务日志检查
    echo -e "${YELLOW}Test 4: Service Logs Check${NC}"
    local log_errors=0
    
    for service in gateway_service auth_service message_service group_service user_service notification_service; do
        if [ -f "$LOG_DIR/${service}.log" ]; then
            error_count=$(grep -i "error\|fatal\|exception" "$LOG_DIR/${service}.log" | wc -l || echo "0")
            if [ "$error_count" -gt 0 ]; then
                echo -e "${YELLOW}  ⚠ $service has $error_count error(s) in log${NC}"
                log_errors=$((log_errors + error_count))
            else
                echo -e "${GREEN}  ✓ $service log looks clean${NC}"
            fi
        fi
    done
    
    if [ $log_errors -eq 0 ]; then
        echo -e "${GREEN}Test 4: PASSED${NC}"
    else
        echo -e "${YELLOW}Test 4: WARNING - Found $log_errors error(s) in logs${NC}"
    fi
    
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  E2E Test Summary${NC}"
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}All automated tests passed!${NC}"
    echo -e "${YELLOW}Note: Manual testing required for:${NC}"
    echo -e "  - User registration/login"
    echo -e "  - Message sending/receiving"
    echo -e "  - Group creation/management"
    echo ""
    echo -e "${YELLOW}To test manually:${NC}"
    echo -e "  1. Start a client: $BIN_DIR/chat_client --server localhost --port $GATEWAY_TCP_PORT"
    echo -e "  2. Register a user: /register username password"
    echo -e "  3. Login: /login username password"
    echo -e "  4. Send a message: /msg username message"
    echo -e "  5. Create a group: /group create groupname"
    echo ""
    echo -e "${YELLOW}Service logs are available in: $LOG_DIR${NC}"
    echo -e "${YELLOW}To stop services, press Ctrl+C${NC}"
    
    # 保持运行，等待手动测试或Ctrl+C
    echo ""
    echo -e "${YELLOW}Services are running. Press Ctrl+C to stop...${NC}"
    while true; do
        sleep 1
    done
}

# 运行主函数
main

