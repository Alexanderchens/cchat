# Nginx配置指南

## 1. Nginx在架构中的作用

### 1.1 核心功能
- **API网关**: 统一入口，路由请求到后端服务
- **负载均衡**: 分发请求到多个Gateway Service实例
- **反向代理**: 隐藏后端服务细节
- **SSL终止**: 处理HTTPS/TLS加密
- **限流保护**: 防止请求过载
- **健康检查**: 自动剔除不健康实例

### 1.2 架构位置
```
Clients → Nginx (负载均衡) → Gateway Services → 微服务
```

## 2. 基础配置

### 2.1 主配置文件 (nginx.conf)

```nginx
user nginx;
worker_processes auto;
error_log /var/log/nginx/error.log warn;
pid /var/run/nginx.pid;

events {
    worker_connections 1024;
    use epoll;
    multi_accept on;
}

http {
    include /etc/nginx/mime.types;
    default_type application/octet-stream;
    
    log_format main '$remote_addr - $remote_user [$time_local] "$request" '
                    '$status $body_bytes_sent "$http_referer" '
                    '"$http_user_agent" "$http_x_forwarded_for"';
    
    access_log /var/log/nginx/access.log main;
    
    sendfile on;
    tcp_nopush on;
    tcp_nodelay on;
    keepalive_timeout 65;
    types_hash_max_size 2048;
    client_max_body_size 20M;
    
    # Gzip压缩
    gzip on;
    gzip_vary on;
    gzip_proxied any;
    gzip_comp_level 6;
    gzip_types text/plain text/css text/xml text/javascript 
               application/json application/javascript application/xml+rss;
    
    # 包含站点配置
    include /etc/nginx/conf.d/*.conf;
}
```

## 3. Gateway Service负载均衡配置

### 3.1 upstream配置

```nginx
# Gateway服务上游配置
upstream gateway_services {
    # 负载均衡算法：least_conn (最少连接)
    least_conn;
    
    # 服务实例
    server gateway1:8080 max_fails=3 fail_timeout=30s weight=1;
    server gateway2:8080 max_fails=3 fail_timeout=30s weight=1;
    server gateway3:8080 max_fails=3 fail_timeout=30s weight=1;
    
    # 保持连接
    keepalive 32;
    keepalive_requests 100;
    keepalive_timeout 60s;
}

# 健康检查配置（需要nginx_upstream_check_module模块）
upstream gateway_services {
    least_conn;
    server gateway1:8080;
    server gateway2:8080;
    server gateway3:8080;
    
    check interval=3000 rise=2 fall=3 timeout=1000 type=http;
    check_http_send "GET /health HTTP/1.0\r\n\r\n";
    check_http_expect_alive http_2xx http_3xx;
}
```

### 3.2 负载均衡算法选择

- **least_conn**: 最少连接数（推荐用于长连接）
- **ip_hash**: IP哈希（保证同一IP访问同一实例）
- **round_robin**: 轮询（默认）
- **weight**: 加权轮询

## 4. 完整站点配置

### 4.1 TCP/WebSocket代理配置

```nginx
# TCP代理配置（用于客户端TCP连接）
stream {
    # 日志格式
    log_format basic '$remote_addr [$time_local] '
                     '$protocol $status $bytes_sent $bytes_received '
                     '$session_time';
    
    access_log /var/log/nginx/stream_access.log basic;
    
    # Gateway服务TCP负载均衡
    upstream gateway_tcp {
        least_conn;
        server gateway1:8888 max_fails=3 fail_timeout=30s;
        server gateway2:8888 max_fails=3 fail_timeout=30s;
        server gateway3:8888 max_fails=3 fail_timeout=30s;
    }
    
    # TCP服务器配置
    server {
        listen 8888;
        proxy_pass gateway_tcp;
        proxy_timeout 1s;
        proxy_responses 1;
        error_log /var/log/nginx/tcp_error.log;
    }
}

# HTTP配置
http {
    # Gateway服务HTTP负载均衡
    upstream gateway_http {
        least_conn;
        server gateway1:8080 max_fails=3 fail_timeout=30s;
        server gateway2:8080 max_fails=3 fail_timeout=30s;
        server gateway3:8080 max_fails=3 fail_timeout=30s;
        keepalive 32;
    }
    
    # 限流配置
    limit_req_zone $binary_remote_addr zone=api_limit:10m rate=100r/s;
    limit_req_zone $binary_remote_addr zone=login_limit:10m rate=10r/m;
    
    # 限流连接数
    limit_conn_zone $binary_remote_addr zone=conn_limit:10m;
    
    server {
        listen 80;
        server_name chat.example.com;
        
        # 客户端最大连接数
        limit_conn conn_limit 10;
        
        # 健康检查端点（不限制）
        location /health {
            access_log off;
            return 200 "healthy\n";
            add_header Content-Type text/plain;
        }
        
        # 登录接口限流
        location /api/auth/login {
            limit_req zone=login_limit burst=5 nodelay;
            proxy_pass http://gateway_http;
            proxy_set_header Host $host;
            proxy_set_header X-Real-IP $remote_addr;
            proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
            proxy_set_header X-Forwarded-Proto $scheme;
        }
        
        # API接口限流
        location /api/ {
            limit_req zone=api_limit burst=20 nodelay;
            proxy_pass http://gateway_http;
            proxy_set_header Host $host;
            proxy_set_header X-Real-IP $remote_addr;
            proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
            proxy_set_header X-Forwarded-Proto $scheme;
            
            # 超时配置
            proxy_connect_timeout 5s;
            proxy_send_timeout 10s;
            proxy_read_timeout 10s;
            
            # 故障转移
            proxy_next_upstream error timeout invalid_header 
                                 http_500 http_502 http_503 http_504;
            proxy_next_upstream_tries 3;
            proxy_next_upstream_timeout 10s;
        }
        
        # WebSocket支持（如需要）
        location /ws {
            proxy_pass http://gateway_http;
            proxy_http_version 1.1;
            proxy_set_header Upgrade $http_upgrade;
            proxy_set_header Connection "upgrade";
            proxy_set_header Host $host;
            proxy_set_header X-Real-IP $remote_addr;
            proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
            proxy_read_timeout 3600s;
        }
    }
}
```

## 5. SSL/TLS配置

### 5.1 HTTPS配置

```nginx
server {
    listen 443 ssl http2;
    server_name chat.example.com;
    
    # SSL证书配置
    ssl_certificate /etc/nginx/ssl/chat.example.com.crt;
    ssl_certificate_key /etc/nginx/ssl/chat.example.com.key;
    
    # SSL优化配置
    ssl_protocols TLSv1.2 TLSv1.3;
    ssl_ciphers HIGH:!aNULL:!MD5;
    ssl_prefer_server_ciphers on;
    ssl_session_cache shared:SSL:10m;
    ssl_session_timeout 10m;
    
    # HSTS
    add_header Strict-Transport-Security "max-age=31536000; includeSubDomains" always;
    
    location / {
        proxy_pass http://gateway_http;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
    }
}

# HTTP重定向到HTTPS
server {
    listen 80;
    server_name chat.example.com;
    return 301 https://$server_name$request_uri;
}
```

## 6. 高级配置

### 6.1 缓存配置

```nginx
# 代理缓存配置
proxy_cache_path /var/cache/nginx levels=1:2 keys_zone=api_cache:10m 
                 max_size=1g inactive=60m use_temp_path=off;

server {
    location /api/user/info {
        proxy_cache api_cache;
        proxy_cache_valid 200 5m;
        proxy_cache_key "$scheme$request_method$host$request_uri";
        proxy_cache_use_stale error timeout updating http_500 http_502 http_503 http_504;
        
        proxy_pass http://gateway_http;
        proxy_set_header Host $host;
    }
}
```

### 6.2 访问控制

```nginx
# IP白名单
location /api/admin/ {
    allow 192.168.1.0/24;
    allow 10.0.0.0/8;
    deny all;
    
    proxy_pass http://gateway_http;
}

# 基于认证的访问控制
location /api/ {
    auth_basic "Restricted";
    auth_basic_user_file /etc/nginx/.htpasswd;
    
    proxy_pass http://gateway_http;
}
```

### 6.3 日志配置

```nginx
# 自定义日志格式
log_format detailed '$remote_addr - $remote_user [$time_local] '
                    '"$request" $status $body_bytes_sent '
                    '"$http_referer" "$http_user_agent" '
                    'rt=$request_time uct="$upstream_connect_time" '
                    'uht="$upstream_header_time" urt="$upstream_response_time"';

# 不同location使用不同日志
location /api/ {
    access_log /var/log/nginx/api_access.log detailed;
    error_log /var/log/nginx/api_error.log warn;
    
    proxy_pass http://gateway_http;
}
```

## 7. 监控和健康检查

### 7.1 状态页面

```nginx
# 需要nginx-module-vts模块
location /nginx_status {
    vhost_traffic_status_display;
    vhost_traffic_status_display_format html;
    access_log off;
}

# 基础状态页面
location /nginx_status {
    stub_status on;
    access_log off;
    allow 127.0.0.1;
    deny all;
}
```

### 7.2 健康检查脚本

```bash
#!/bin/bash
# health_check.sh

GATEWAY_SERVERS=("gateway1:8080" "gateway2:8080" "gateway3:8080")

for server in "${GATEWAY_SERVERS[@]}"; do
    if curl -f -s "http://${server}/health" > /dev/null; then
        echo "✓ ${server} is healthy"
    else
        echo "✗ ${server} is down"
        # 可以发送告警通知
    fi
done
```

## 8. 性能优化

### 8.1 连接优化

```nginx
http {
    # 连接池
    upstream gateway_http {
        least_conn;
        server gateway1:8080;
        server gateway2:8080;
        keepalive 32;
        keepalive_requests 100;
        keepalive_timeout 60s;
    }
    
    # 启用HTTP/2
    listen 443 ssl http2;
    
    # 启用gzip压缩
    gzip on;
    gzip_comp_level 6;
    gzip_min_length 1000;
}
```

### 8.2 缓冲区优化

```nginx
server {
    # 代理缓冲区
    proxy_buffering on;
    proxy_buffer_size 4k;
    proxy_buffers 8 4k;
    proxy_busy_buffers_size 8k;
    
    # 临时文件
    proxy_temp_path /var/tmp/nginx/proxy;
    proxy_max_temp_file_size 0;
}
```

## 9. Docker部署配置

### 9.1 Dockerfile

```dockerfile
FROM nginx:alpine

# 复制配置文件
COPY nginx.conf /etc/nginx/nginx.conf
COPY conf.d/ /etc/nginx/conf.d/

# 创建缓存目录
RUN mkdir -p /var/cache/nginx

EXPOSE 80 443 8888

CMD ["nginx", "-g", "daemon off;"]
```

### 9.2 docker-compose.yml

```yaml
version: '3.8'

services:
  nginx:
    build: .
    ports:
      - "80:80"
      - "443:443"
      - "8888:8888"
    volumes:
      - ./nginx.conf:/etc/nginx/nginx.conf
      - ./conf.d:/etc/nginx/conf.d
      - ./ssl:/etc/nginx/ssl
      - nginx_cache:/var/cache/nginx
    depends_on:
      - gateway1
      - gateway2
      - gateway3
    restart: always
    networks:
      - chat_network

  gateway1:
    image: chat-gateway:latest
    expose:
      - "8080"
      - "8888"
    networks:
      - chat_network

  gateway2:
    image: chat-gateway:latest
    expose:
      - "8080"
      - "8888"
    networks:
      - chat_network

  gateway3:
    image: chat-gateway:latest
    expose:
      - "8080"
      - "8888"
    networks:
      - chat_network

volumes:
  nginx_cache:

networks:
  chat_network:
    driver: bridge
```

## 10. 故障处理

### 10.1 常见问题

1. **502 Bad Gateway**
   - 检查后端服务是否运行
   - 检查upstream配置
   - 检查网络连接

2. **504 Gateway Timeout**
   - 增加proxy_read_timeout
   - 检查后端服务性能

3. **连接数过多**
   - 调整worker_connections
   - 增加worker_processes
   - 使用连接池

### 10.2 故障转移

```nginx
upstream gateway_http {
    least_conn;
    server gateway1:8080 max_fails=3 fail_timeout=30s;
    server gateway2:8080 max_fails=3 fail_timeout=30s backup;  # 备份服务器
    server gateway3:8080 down;  # 临时下线
}
```

## 11. 安全配置

### 11.1 隐藏Nginx版本

```nginx
http {
    server_tokens off;
}
```

### 11.2 防止DDoS

```nginx
# 限制请求频率
limit_req_zone $binary_remote_addr zone=ddos_limit:10m rate=10r/s;

server {
    location / {
        limit_req zone=ddos_limit burst=20 nodelay;
        proxy_pass http://gateway_http;
    }
}
```

### 11.3 安全头

```nginx
server {
    add_header X-Frame-Options "SAMEORIGIN" always;
    add_header X-Content-Type-Options "nosniff" always;
    add_header X-XSS-Protection "1; mode=block" always;
    add_header Referrer-Policy "no-referrer-when-downgrade" always;
}
```

## 12. 配置验证和重载

### 12.1 配置验证

```bash
# 检查配置语法
nginx -t

# 检查配置并显示文件路径
nginx -T
```

### 12.2 重载配置

```bash
# 优雅重载（不中断服务）
nginx -s reload

# 重启Nginx
systemctl restart nginx
```

## 13. 监控指标

### 13.1 关键指标
- **QPS**: 每秒请求数
- **响应时间**: 平均响应时间
- **错误率**: 5xx错误比例
- **连接数**: 当前活跃连接数
- **后端健康**: 后端服务健康状态

### 13.2 Prometheus监控（可选）

```nginx
# 需要nginx-prometheus-exporter
location /metrics {
    stub_status on;
    access_log off;
}
```

