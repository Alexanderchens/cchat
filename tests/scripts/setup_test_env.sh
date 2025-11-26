#!/bin/bash

# 设置测试环境脚本
# 用于启动测试所需的基础设施

set -e

echo "=== Setting up test environment ==="

# 检查Docker是否运行
if ! docker info >/dev/null 2>&1; then
    echo "Error: Docker is not running"
    exit 1
fi

# 启动基础设施服务
echo "Starting infrastructure services..."
docker-compose up -d mysql redis consul

# 等待服务就绪
echo "Waiting for services to be ready..."
sleep 5

# 检查MySQL
echo -n "Checking MySQL... "
for i in {1..30}; do
    if docker-compose exec -T mysql mysqladmin ping -h localhost --silent 2>/dev/null; then
        echo "OK"
        break
    fi
    if [ $i -eq 30 ]; then
        echo "FAILED"
        exit 1
    fi
    sleep 1
done

# 检查Redis
echo -n "Checking Redis... "
for i in {1..30}; do
    if docker-compose exec -T redis redis-cli ping 2>/dev/null | grep -q PONG; then
        echo "OK"
        break
    fi
    if [ $i -eq 30 ]; then
        echo "FAILED"
        exit 1
    fi
    sleep 1
done

# 检查Consul
echo -n "Checking Consul... "
for i in {1..30}; do
    if curl -s http://localhost:8500/v1/status/leader >/dev/null 2>&1; then
        echo "OK"
        break
    fi
    if [ $i -eq 30 ]; then
        echo "FAILED"
        exit 1
    fi
    sleep 1
done

echo ""
echo "=== Test environment ready ==="
echo "MySQL: localhost:3306"
echo "Redis: localhost:6379"
echo "Consul: http://localhost:8500"

