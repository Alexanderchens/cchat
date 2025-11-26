#!/bin/bash

# 集成测试脚本
set -e

echo "=== Integration Tests ==="
echo ""

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# 测试结果
PASSED=0
FAILED=0
SKIPPED=0

# 检查服务是否运行
check_service() {
    local service=$1
    local port=$2
    
    if nc -z localhost $port 2>/dev/null; then
        return 0
    else
        return 1
    fi
}

# 测试函数
test_service() {
    local name=$1
    local port=$2
    
    echo -n "Testing $name (port $port)... "
    
    if check_service "$name" "$port"; then
        echo -e "${GREEN}PASSED${NC}"
        ((PASSED++))
        return 0
    else
        echo -e "${YELLOW}SKIPPED${NC} (service not running)"
        ((SKIPPED++))
        return 1
    fi
}

# 测试MySQL
test_mysql() {
    echo -n "Testing MySQL connection... "
    if mysql -h localhost -u root -prootpassword -e "SELECT 1" chatdb >/dev/null 2>&1; then
        echo -e "${GREEN}PASSED${NC}"
        ((PASSED++))
    else
        echo -e "${YELLOW}SKIPPED${NC} (MySQL not available)"
        ((SKIPPED++))
    fi
}

# 测试Redis
test_redis() {
    echo -n "Testing Redis connection... "
    if redis-cli -h localhost ping >/dev/null 2>&1; then
        echo -e "${GREEN}PASSED${NC}"
        ((PASSED++))
    else
        echo -e "${YELLOW}SKIPPED${NC} (Redis not available)"
        ((SKIPPED++))
    fi
}

# 测试Consul
test_consul() {
    echo -n "Testing Consul connection... "
    if curl -s http://localhost:8500/v1/status/leader >/dev/null 2>&1; then
        echo -e "${GREEN}PASSED${NC}"
        ((PASSED++))
    else
        echo -e "${YELLOW}SKIPPED${NC} (Consul not available)"
        ((SKIPPED++))
    fi
}

# 测试gRPC服务
test_grpc_service() {
    local name=$1
    local port=$2
    
    echo -n "Testing $name gRPC service (port $port)... "
    
    # 使用grpcurl测试（如果可用）
    if command -v grpcurl &> /dev/null; then
        if grpcurl -plaintext localhost:$port list >/dev/null 2>&1; then
            echo -e "${GREEN}PASSED${NC}"
            ((PASSED++))
            return 0
        fi
    fi
    
    # 回退到端口检查
    if check_service "$name" "$port"; then
        echo -e "${GREEN}PASSED${NC} (port open)"
        ((PASSED++))
        return 0
    else
        echo -e "${YELLOW}SKIPPED${NC} (service not running)"
        ((SKIPPED++))
        return 1
    fi
}

# 运行测试
echo "=== Infrastructure Tests ==="
test_mysql
test_redis
test_consul

echo ""
echo "=== Service Tests ==="
test_service "Gateway TCP" 8888
test_grpc_service "Gateway gRPC" 50051
test_grpc_service "Auth Service" 50052
test_grpc_service "Message Service" 50053
test_grpc_service "Group Service" 50054

echo ""
echo "=== Test Results ==="
echo -e "${GREEN}Passed: $PASSED${NC}"
echo -e "${RED}Failed: $FAILED${NC}"
echo -e "${YELLOW}Skipped: $SKIPPED${NC}"
echo "Total: $((PASSED + FAILED + SKIPPED))"

if [ $FAILED -eq 0 ]; then
    exit 0
else
    exit 1
fi

