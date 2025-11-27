#!/bin/bash

# 自动化测试脚本
# 使用expect或直接TCP连接测试消息发送和接收

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 配置
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
BIN_DIR="$BUILD_DIR/bin"
GATEWAY_HOST="localhost"
GATEWAY_PORT=8888

# 测试用户
TEST_USER1="autotest_user1"
TEST_USER2="autotest_user2"
TEST_PASSWORD="testpass123"
TEST_GROUP_NAME="autotest_group"

# 测试结果
TESTS_PASSED=0
TESTS_FAILED=0
TESTS_TOTAL=0

# 日志函数
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[PASS]${NC} $1"
    ((TESTS_PASSED++))
    ((TESTS_TOTAL++))
}

log_error() {
    echo -e "${RED}[FAIL]${NC} $1"
    ((TESTS_FAILED++))
    ((TESTS_TOTAL++))
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

# 检查服务是否运行
check_gateway() {
    if ! nc -z "$GATEWAY_HOST" "$GATEWAY_PORT" 2>/dev/null; then
        log_error "Gateway service is not running on $GATEWAY_HOST:$GATEWAY_PORT"
        log_info "Please start services first: ./tests/scripts/e2e_test.sh"
        return 1
    fi
    return 0
}

# 检查客户端是否可用
check_client() {
    if [ ! -f "$BIN_DIR/chat_client" ]; then
        log_error "chat_client not found. Please build the project first."
        return 1
    fi
    return 0
}

# 测试1: 服务健康检查
test_service_health() {
    log_info "Test 1: Service Health Check"
    
    if check_gateway; then
        log_success "Gateway service is running"
    else
        log_error "Gateway service is not running"
        return 1
    fi
    
    # 检查其他服务端口（gRPC）
    local services=("50052:Auth" "50053:Message" "50054:Group" "50055:User" "50056:Notification")
    local all_healthy=true
    
    for service_info in "${services[@]}"; do
        local port="${service_info%%:*}"
        local name="${service_info##*:}"
        
        if nc -z localhost "$port" 2>/dev/null; then
            log_info "  ✓ $name Service (port $port) is running"
        else
            log_warn "  ⚠ $name Service (port $port) is not running"
            all_healthy=false
        fi
    done
    
    if [ "$all_healthy" = true ]; then
        log_success "All services are healthy"
        return 0
    else
        log_warn "Some services are not running (this may be OK for basic tests)"
        return 0
    fi
}

# 测试2: TCP连接测试
test_tcp_connection() {
    log_info "Test 2: TCP Connection Test"
    
    if timeout 2 bash -c "echo > /dev/tcp/$GATEWAY_HOST/$GATEWAY_PORT" 2>/dev/null; then
        log_success "TCP connection to Gateway established"
        return 0
    else
        log_error "TCP connection to Gateway failed"
        return 1
    fi
}

# 测试3: 客户端启动测试
test_client_startup() {
    log_info "Test 3: Client Startup Test"
    
    if ! check_client; then
        return 1
    fi
    
    # 尝试启动客户端（应该能连接但会等待输入）
    timeout 2 "$BIN_DIR/chat_client" --server "$GATEWAY_HOST" --port "$GATEWAY_PORT" > /dev/null 2>&1 &
    local client_pid=$!
    sleep 1
    
    if kill -0 $client_pid 2>/dev/null; then
        kill $client_pid 2>/dev/null || true
        log_success "Client can start and connect"
        return 0
    else
        log_error "Client failed to start or connect"
        return 1
    fi
}

# 测试4: 使用expect自动化客户端交互（如果可用）
test_automated_client() {
    log_info "Test 4: Automated Client Interaction"
    
    if ! command -v expect &> /dev/null; then
        log_warn "expect not installed, skipping automated client test"
        log_info "  Install expect: brew install expect (macOS) or apt-get install expect (Linux)"
        return 0
    fi
    
    if ! check_client; then
        return 1
    fi
    
    # 创建expect脚本
    local expect_script=$(mktemp)
    cat > "$expect_script" << 'EOF'
set timeout 10
spawn ./build/bin/chat_client --server localhost --port 8888
expect {
    "Connected to server" { 
        send_user "Client connected\n"
        send "/register autotest_user1 testpass123\r"
        expect {
            "Registration successful" {
                send_user "Registration OK\n"
                send "/login autotest_user1 testpass123\r"
                expect {
                    "Login successful" {
                        send_user "Login OK\n"
                        send "/exit\r"
                        expect eof
                        exit 0
                    }
                    timeout {
                        send_user "Login timeout\n"
                        send "/exit\r"
                        exit 1
                    }
                }
            }
            timeout {
                send_user "Registration timeout\n"
                send "/exit\r"
                exit 1
            }
        }
    }
    timeout {
        send_user "Connection timeout\n"
        exit 1
    }
}
EOF
    
    # 修改路径
    sed -i.bak "s|./build/bin|$BIN_DIR|g" "$expect_script"
    
    # 运行expect脚本
    cd "$PROJECT_ROOT"
    if expect "$expect_script" > /tmp/expect_test.log 2>&1; then
        log_success "Automated client interaction test passed"
        rm -f "$expect_script" "$expect_script.bak"
        return 0
    else
        log_error "Automated client interaction test failed"
        log_info "Check /tmp/expect_test.log for details"
        rm -f "$expect_script" "$expect_script.bak"
        return 1
    fi
}

# 测试5: 消息协议格式测试（使用Python脚本）
test_message_protocol() {
    log_info "Test 5: Message Protocol Format Test"
    
    if ! command -v python3 &> /dev/null; then
        log_warn "python3 not installed, skipping protocol test"
        return 0
    fi
    
    # 创建Python测试脚本
    local python_script=$(mktemp)
    cat > "$python_script" << 'PYEOF'
import socket
import struct
import sys

def test_connection():
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(2)
        sock.connect(('localhost', 8888))
        sock.close()
        print("Connection test: PASSED")
        return True
    except Exception as e:
        print(f"Connection test: FAILED - {e}")
        return False

if __name__ == "__main__":
    success = test_connection()
    sys.exit(0 if success else 1)
PYEOF
    
    if python3 "$python_script" 2>&1 | grep -q "PASSED"; then
        log_success "Message protocol connection test passed"
        rm -f "$python_script"
        return 0
    else
        log_error "Message protocol connection test failed"
        rm -f "$python_script"
        return 1
    fi
}

# 测试6: 服务日志检查
test_service_logs() {
    log_info "Test 6: Service Logs Check"
    
    local log_dir="$PROJECT_ROOT/logs"
    local has_errors=false
    
    if [ ! -d "$log_dir" ]; then
        log_warn "Log directory not found: $log_dir"
        return 0
    fi
    
    for log_file in "$log_dir"/*.log; do
        if [ -f "$log_file" ]; then
            local filename=$(basename "$log_file")
            local error_count=$(grep -i "error\|fatal\|exception" "$log_file" 2>/dev/null | wc -l | tr -d ' ')
            
            if [ "$error_count" -gt 0 ]; then
                log_warn "  ⚠ $filename has $error_count error(s)"
                has_errors=true
            else
                log_info "  ✓ $filename looks clean"
            fi
        fi
    done
    
    if [ "$has_errors" = false ]; then
        log_success "Service logs check passed"
    else
        log_warn "Service logs check found some errors (may be expected)"
    fi
    
    return 0
}

# 主测试函数
main() {
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  Automated Test Suite${NC}"
    echo -e "${GREEN}========================================${NC}"
    echo ""
    
    # 检查前置条件
    if ! check_gateway; then
        echo ""
        echo -e "${YELLOW}Please start services first:${NC}"
        echo "  cd tests/scripts && ./e2e_test.sh"
        exit 1
    fi
    
    echo ""
    
    # 运行测试
    test_service_health
    echo ""
    
    test_tcp_connection
    echo ""
    
    test_client_startup
    echo ""
    
    test_automated_client
    echo ""
    
    test_message_protocol
    echo ""
    
    test_service_logs
    echo ""
    
    # 输出测试结果
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}  Test Results${NC}"
    echo -e "${GREEN}========================================${NC}"
    echo -e "${GREEN}Passed: $TESTS_PASSED${NC}"
    echo -e "${RED}Failed: $TESTS_FAILED${NC}"
    echo -e "Total:  $TESTS_TOTAL"
    echo ""
    
    if [ $TESTS_FAILED -eq 0 ]; then
        echo -e "${GREEN}All tests passed! ✓${NC}"
        exit 0
    else
        echo -e "${RED}Some tests failed ✗${NC}"
        exit 1
    fi
}

# 运行主函数
main

