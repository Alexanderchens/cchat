# 环境设置指南

## 快速设置

### 1. 安装依赖

#### macOS (使用Homebrew)
```bash
# 安装MySQL和Redis
brew install mysql redis

# 启动服务
brew services start mysql
brew services start redis

# 验证服务
mysqladmin ping
redis-cli ping
```

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install -y mysql-server redis-server

# 启动服务
sudo systemctl start mysql
sudo systemctl start redis-server

# 验证服务
sudo systemctl status mysql
sudo systemctl status redis-server
```

### 2. 配置数据库

```bash
# 创建数据库
mysql -u root -e "CREATE DATABASE IF NOT EXISTS chatdb CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;"

# 初始化表结构
mysql -u root chatdb < infrastructure/mysql/init.sql

# 验证表创建
mysql -u root -e "SHOW TABLES FROM chatdb;"
```

### 3. 验证安装

```bash
# 运行服务检查脚本
./tests/scripts/check_services.sh

# 运行数据库连接测试
./tests/scripts/test_db_connection.sh
```

## 服务管理

### 启动服务
```bash
# 使用便捷脚本
./tests/scripts/start_services.sh

# 或手动启动
brew services start mysql
brew services start redis
```

### 停止服务
```bash
brew services stop mysql
brew services stop redis
```

### 查看服务状态
```bash
brew services list
```

## 数据库配置

### MySQL配置

**默认配置：**
- Host: localhost
- Port: 3306
- User: root
- Password: (空，首次安装)
- Database: chatdb

**设置root密码（可选）：**
```bash
mysql_secure_installation
```

**创建专用用户（推荐）：**
```sql
CREATE USER 'chatuser'@'localhost' IDENTIFIED BY 'chatpassword';
GRANT ALL PRIVILEGES ON chatdb.* TO 'chatuser'@'localhost';
FLUSH PRIVILEGES;
```

### Redis配置

**默认配置：**
- Host: localhost
- Port: 6379
- Password: (无，默认配置)

**设置密码（可选）：**
编辑 `/opt/homebrew/etc/redis.conf` (macOS) 或 `/etc/redis/redis.conf` (Linux):
```
requirepass your_password
```

然后重启Redis:
```bash
brew services restart redis
```

## 故障排查

### MySQL问题

**问题：** 无法连接MySQL
```bash
# 检查服务状态
brew services list | grep mysql

# 检查端口
lsof -i :3306

# 查看日志
tail -f /opt/homebrew/var/mysql/*.err
```

**问题：** 忘记root密码
```bash
# 停止MySQL
brew services stop mysql

# 以安全模式启动
mysqld_safe --skip-grant-tables &

# 重置密码
mysql -u root
mysql> ALTER USER 'root'@'localhost' IDENTIFIED BY 'new_password';
mysql> FLUSH PRIVILEGES;
mysql> exit;

# 重启MySQL
brew services restart mysql
```

### Redis问题

**问题：** 无法连接Redis
```bash
# 检查服务状态
brew services list | grep redis

# 检查端口
lsof -i :6379

# 测试连接
redis-cli ping
```

**问题：** Redis内存不足
```bash
# 查看内存使用
redis-cli INFO memory

# 清理数据（谨慎使用）
redis-cli FLUSHALL
```

## 开发环境配置

### 环境变量（可选）

创建 `.env` 文件：
```bash
DB_HOST=localhost
DB_PORT=3306
DB_NAME=chatdb
DB_USER=root
DB_PASSWORD=

REDIS_HOST=localhost
REDIS_PORT=6379
REDIS_PASSWORD=
```

### 使用Docker（可选）

如果不想在本地安装，可以使用Docker：
```bash
docker-compose up -d mysql redis
```

## 下一步

1. ✅ MySQL和Redis已安装并运行
2. ✅ 数据库已创建并初始化
3. 可以开始编译和运行服务
4. 可以运行集成测试

