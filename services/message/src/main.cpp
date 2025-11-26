#include "MessageService.h"
#include "Logger.h"
#include <iostream>
#include <csignal>
#include <cstdlib>

std::unique_ptr<chat::message::MessageService> g_service;

void signalHandler(int signal) {
    if (g_service) {
        LOG_INFO("Received signal " + std::to_string(signal) + ", shutting down...");
        g_service->stop();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
    // 解析命令行参数
    int grpc_port = 50053;
    std::string db_host = "localhost";
    int db_port = 3306;
    std::string db_name = "chatdb";
    std::string db_user = "root";
    std::string db_password = "password";
    std::string redis_host = "localhost";
    int redis_port = 6379;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--grpc-port" && i + 1 < argc) {
            grpc_port = std::stoi(argv[++i]);
        } else if (arg == "--db-host" && i + 1 < argc) {
            db_host = argv[++i];
        } else if (arg == "--db-port" && i + 1 < argc) {
            db_port = std::stoi(argv[++i]);
        } else if (arg == "--db-name" && i + 1 < argc) {
            db_name = argv[++i];
        } else if (arg == "--db-user" && i + 1 < argc) {
            db_user = argv[++i];
        } else if (arg == "--db-password" && i + 1 < argc) {
            db_password = argv[++i];
        } else if (arg == "--redis-host" && i + 1 < argc) {
            redis_host = argv[++i];
        } else if (arg == "--redis-port" && i + 1 < argc) {
            redis_port = std::stoi(argv[++i]);
        } else if (arg == "--help") {
            std::cout << "Usage: message_service [options]\n"
                      << "Options:\n"
                      << "  --grpc-port PORT     gRPC port (default: 50053)\n"
                      << "  --db-host HOST       MySQL host (default: localhost)\n"
                      << "  --db-port PORT       MySQL port (default: 3306)\n"
                      << "  --db-name NAME       Database name (default: chatdb)\n"
                      << "  --db-user USER       Database user (default: root)\n"
                      << "  --db-password PASS   Database password (default: password)\n"
                      << "  --redis-host HOST    Redis host (default: localhost)\n"
                      << "  --redis-port PORT    Redis port (default: 6379)\n"
                      << "  --help               Show this help message\n";
            return 0;
        }
    }
    
    // 设置信号处理
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // 初始化日志
    chat::common::Logger::getInstance().setLogLevel(chat::common::LogLevel::INFO);
    chat::common::Logger::getInstance().setLogFile("message.log");
    
    LOG_INFO("Starting Message Service...");
    LOG_INFO("gRPC Port: " + std::to_string(grpc_port));
    
    // 创建并启动服务
    g_service = std::make_unique<chat::message::MessageService>(
        grpc_port, db_host, db_port, db_name, db_user, db_password,
        redis_host, redis_port
    );
    
    if (!g_service->start()) {
        LOG_ERROR("Failed to start Message Service");
        return 1;
    }
    
    // 运行服务
    g_service->run();
    
    return 0;
}

