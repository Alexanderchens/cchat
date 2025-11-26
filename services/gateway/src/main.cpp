#include "GatewayService.h"
#include "Logger.h"
#include <iostream>
#include <csignal>
#include <cstdlib>

std::unique_ptr<chat::gateway::GatewayService> g_service;

void signalHandler(int signal) {
    if (g_service) {
        LOG_INFO("Received signal " + std::to_string(signal) + ", shutting down...");
        g_service->stop();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
    // 解析命令行参数
    int tcp_port = 8888;
    int grpc_port = 50051;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--tcp-port" && i + 1 < argc) {
            tcp_port = std::stoi(argv[++i]);
        } else if (arg == "--grpc-port" && i + 1 < argc) {
            grpc_port = std::stoi(argv[++i]);
        } else if (arg == "--help") {
            std::cout << "Usage: gateway_service [options]\n"
                      << "Options:\n"
                      << "  --tcp-port PORT    TCP port for client connections (default: 8888)\n"
                      << "  --grpc-port PORT   gRPC port for service communication (default: 50051)\n"
                      << "  --help             Show this help message\n";
            return 0;
        }
    }
    
    // 设置信号处理
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // 初始化日志
    chat::common::Logger::getInstance().setLogLevel(chat::common::LogLevel::INFO);
    chat::common::Logger::getInstance().setLogFile("gateway.log");
    
    LOG_INFO("Starting Gateway Service...");
    LOG_INFO("TCP Port: " + std::to_string(tcp_port));
    LOG_INFO("gRPC Port: " + std::to_string(grpc_port));
    
    // 创建并启动服务
    g_service = std::make_unique<chat::gateway::GatewayService>(tcp_port, grpc_port);
    
    if (!g_service->start()) {
        LOG_ERROR("Failed to start Gateway Service");
        return 1;
    }
    
    // 运行服务
    g_service->run();
    
    return 0;
}

