#!/bin/bash

# 交互式客户端测试脚本
# 提供便捷的测试命令，帮助快速测试客户端功能

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# 配置
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
BIN_DIR="$BUILD_DIR/bin"
GATEWAY_HOST="localhost"
GATEWAY_PORT=8888

# 打印使用说明
print_usage() {
    echo -e "${CYAN}========================================${NC}"
    echo -e "${CYAN}  Interactive Client Test Helper${NC}"
    echo -e "${CYAN}========================================${NC}"
    echo ""
    echo "Usage: $0 [command]"
    echo ""
    echo "Commands:"
    echo "  start-client1    Start first test client (user1)"
    echo "  start-client2    Start second test client (user2)"
    echo "  check-services   Check if all services are running"
    echo "  quick-test       Run quick automated tests"
    echo "  help             Show this help message"
    echo ""
    echo "Examples:"
    echo "  $0 start-client1    # Start client in current terminal"
    echo "  $0 check-services  # Check service status"
    echo ""
}

# 检查服务状态
check_services() {
    echo -e "${BLUE}Checking services...${NC}"
    echo ""
    
    local all_ok=true
    
    # 检查Gateway
    if nc -z "$GATEWAY_HOST" "$GATEWAY_PORT" 2>/dev/null; then
        echo -e "${GREEN}✓${NC} Gateway Service (TCP $GATEWAY_PORT)"
    else
        echo -e "${RED}✗${NC} Gateway Service (TCP $GATEWAY_PORT) - NOT RUNNING"
        all_ok=false
    fi
    
    # 检查gRPC服务
    local services=(
        "50052:Auth Service"
        "50053:Message Service"
        "50054:Group Service"
        "50055:User Service"
        "50056:Notification Service"
    )
    
    for service_info in "${services[@]}"; do
        local port="${service_info%%:*}"
        local name="${service_info##*:}"
        
        if nc -z localhost "$port" 2>/dev/null; then
            echo -e "${GREEN}✓${NC} $name (gRPC $port)"
        else
            echo -e "${YELLOW}⚠${NC} $name (gRPC $port) - NOT RUNNING"
        fi
    done
    
    echo ""
    
    if [ "$all_ok" = true ]; then
        echo -e "${GREEN}Gateway service is ready for testing!${NC}"
        return 0
    else
        echo -e "${RED}Gateway service is not running.${NC}"
        echo -e "${YELLOW}Please start services first:${NC}"
        echo "  cd tests/scripts && ./e2e_test.sh"
        return 1
    fi
}

# 启动客户端1
start_client1() {
    if [ ! -f "$BIN_DIR/chat_client" ]; then
        echo -e "${RED}Error: chat_client not found. Please build the project first.${NC}"
        exit 1
    fi
    
    echo -e "${CYAN}Starting Client 1 (User: testuser1)${NC}"
    echo -e "${YELLOW}Suggested test commands:${NC}"
    echo "  /register testuser1 password123"
    echo "  /login testuser1 password123"
    echo "  /msg testuser2 Hello!"
    echo "  /group create developers"
    echo "  /group 1 Hello everyone!"
    echo ""
    
    "$BIN_DIR/chat_client" --server "$GATEWAY_HOST" --port "$GATEWAY_PORT"
}

# 启动客户端2
start_client2() {
    if [ ! -f "$BIN_DIR/chat_client" ]; then
        echo -e "${RED}Error: chat_client not found. Please build the project first.${NC}"
        exit 1
    fi
    
    echo -e "${CYAN}Starting Client 2 (User: testuser2)${NC}"
    echo -e "${YELLOW}Suggested test commands:${NC}"
    echo "  /register testuser2 password123"
    echo "  /login testuser2 password123"
    echo "  /msg testuser1 Hi there!"
    echo "  /group join 1"
    echo "  /group 1 Hi team!"
    echo ""
    
    "$BIN_DIR/chat_client" --server "$GATEWAY_HOST" --port "$GATEWAY_PORT"
}

# 快速测试
quick_test() {
    echo -e "${CYAN}Running quick automated tests...${NC}"
    echo ""
    
    if [ -f "$SCRIPT_DIR/automated_test.sh" ]; then
        "$SCRIPT_DIR/automated_test.sh"
    else
        echo -e "${RED}Error: automated_test.sh not found${NC}"
        exit 1
    fi
}

# 主函数
main() {
    case "${1:-help}" in
        start-client1)
            check_services || exit 1
            start_client1
            ;;
        start-client2)
            check_services || exit 1
            start_client2
            ;;
        check-services)
            check_services
            ;;
        quick-test)
            quick_test
            ;;
        help|--help|-h)
            print_usage
            ;;
        *)
            echo -e "${RED}Unknown command: $1${NC}"
            echo ""
            print_usage
            exit 1
            ;;
    esac
}

main "$@"

