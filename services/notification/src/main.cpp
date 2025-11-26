#include "NotificationService.h"
#include "Logger.h"
#include <iostream>
#include <csignal>
#include <cstdlib>

std::unique_ptr<chat::notification::NotificationService> g_service;

void signalHandler(int signal) {
    if (g_service) {
        LOG_INFO("Received signal " + std::to_string(signal) + ", shutting down...");
        g_service->stop();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
    // 解析命令行参数
    int grpc_port = 50056;
    std::string redis_host = "localhost";
    int redis_port = 6379;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--grpc-port" && i + 1 < argc) {
            grpc_port = std::stoi(argv[++i]);
        } else if (arg == "--redis-host" && i + 1 < argc) {
            redis_host = argv[++i];
        } else if (arg == "--redis-port" && i + 1 < argc) {
            redis_port = std::stoi(argv[++i]);
        } else if (arg == "--help") {
            std::cout << "Usage: notification_service [options]\n"
                      << "Options:\n"
                      << "  --grpc-port PORT     gRPC port (default: 50056)\n"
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
    chat::common::Logger::getInstance().setLogFile("notification.log");
    
    LOG_INFO("Starting Notification Service...");
    LOG_INFO("gRPC Port: " + std::to_string(grpc_port));
    
    // 创建并启动服务
    g_service = std::make_unique<chat::notification::NotificationService>(
        grpc_port, redis_host, redis_port
    );
    
    if (!g_service->start()) {
        LOG_ERROR("Failed to start Notification Service");
        return 1;
    }
    
    // 运行服务
    g_service->run();
    
    return 0;
}

