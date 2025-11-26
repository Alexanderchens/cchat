#include "ChatClient.h"
#include "../common/include/Logger.h"
#include <iostream>
#include <csignal>
#include <cstdlib>

std::unique_ptr<chat::client::ChatClient> g_client;

void signalHandler(int signal) {
    if (g_client) {
        LOG_INFO("Received signal " + std::to_string(signal) + ", shutting down...");
        g_client->stop();
    }
    exit(0);
}

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]\n"
              << "Options:\n"
              << "  --server HOST     Server host (default: localhost)\n"
              << "  --port PORT       Server port (default: 8888)\n"
              << "  --help            Show this help message\n";
}

int main(int argc, char* argv[]) {
    std::string server_host = "localhost";
    int server_port = 8888;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--server" && i + 1 < argc) {
            server_host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            server_port = std::stoi(argv[++i]);
        } else if (arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
    }
    
    // 设置信号处理
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // 初始化日志
    chat::common::Logger::getInstance().setLogLevel(chat::common::LogLevel::INFO);
    chat::common::Logger::getInstance().setLogFile("client.log");
    
    LOG_INFO("Starting Chat Client...");
    LOG_INFO("Connecting to server: " + server_host + ":" + std::to_string(server_port));
    
    // 创建客户端
    g_client = std::make_unique<chat::client::ChatClient>();
    
    // 初始化连接
    if (!g_client->initialize(server_host, server_port)) {
        std::cerr << "Failed to initialize client" << std::endl;
        return 1;
    }
    
    // 运行客户端
    g_client->run();
    
    // 清理
    g_client->cleanup();
    
    return 0;
}

