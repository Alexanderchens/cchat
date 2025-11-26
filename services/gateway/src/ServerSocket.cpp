#include "ServerSocket.h"
#include "ClientConnection.h"
#include "Logger.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <errno.h>

namespace chat {
namespace gateway {

ServerSocket::ServerSocket(int port)
    : server_fd_(-1)
    , port_(port)
    , running_(false) {
}

ServerSocket::~ServerSocket() {
    stop();
}

bool ServerSocket::createSocket() {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        LOG_ERROR("Failed to create socket: " + std::string(strerror(errno)));
        return false;
    }
    
    // 设置socket选项
    int opt = 1;
    if (setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        LOG_ERROR("Failed to set SO_REUSEADDR: " + std::string(strerror(errno)));
        close(server_fd_);
        server_fd_ = -1;
        return false;
    }
    
    // 设置非阻塞
    int flags = fcntl(server_fd_, F_GETFL, 0);
    fcntl(server_fd_, F_SETFL, flags | O_NONBLOCK);
    
    return true;
}

bool ServerSocket::start() {
    if (running_) {
        return true;
    }
    
    if (!createSocket()) {
        return false;
    }
    
    // 绑定地址
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port_);
    
    if (bind(server_fd_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG_ERROR("Failed to bind socket: " + std::string(strerror(errno)));
        closeSocket();
        return false;
    }
    
    // 监听
    if (listen(server_fd_, 128) < 0) {
        LOG_ERROR("Failed to listen: " + std::string(strerror(errno)));
        closeSocket();
        return false;
    }
    
    running_ = true;
    LOG_INFO("Server socket listening on port " + std::to_string(port_));
    return true;
}

void ServerSocket::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    closeSocket();
    LOG_INFO("Server socket stopped");
}

void ServerSocket::closeSocket() {
    if (server_fd_ >= 0) {
        close(server_fd_);
        server_fd_ = -1;
    }
}

std::shared_ptr<ClientConnection> ServerSocket::acceptConnection() {
    if (!running_) {
        return nullptr;
    }
    
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    int client_fd = accept(server_fd_, (struct sockaddr*)&client_addr, &addr_len);
    if (client_fd < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            LOG_ERROR("Failed to accept connection: " + std::string(strerror(errno)));
        }
        return nullptr;
    }
    
    return std::make_shared<ClientConnection>(client_fd);
}

} // namespace gateway
} // namespace chat

