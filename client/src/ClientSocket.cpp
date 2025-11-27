#include "ClientSocket.h"
#include "Logger.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>
#include <cstring>
#include <cerrno>
#include <vector>

namespace chat {
namespace client {

ClientSocket::ClientSocket()
    : socket_fd_(-1)
    , connected_(false)
    , server_port_(0) {
}

ClientSocket::~ClientSocket() {
    disconnect();
}

bool ClientSocket::connect(const std::string& server_ip, int port) {
    if (connected_) {
        disconnect();
    }
    
    server_ip_ = server_ip;
    server_port_ = port;
    
    // 创建socket
    socket_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd_ < 0) {
        LOG_ERROR("Failed to create socket: " + std::string(strerror(errno)));
        return false;
    }
    
    // 设置服务器地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    
    // 尝试解析IP地址（支持IPv4格式）
    if (inet_pton(AF_INET, server_ip.c_str(), &server_addr.sin_addr) <= 0) {
        // 如果不是IP地址格式，尝试解析主机名
        struct hostent* host_entry = gethostbyname(server_ip.c_str());
        if (host_entry == nullptr) {
            LOG_ERROR("Invalid server IP address or hostname: " + server_ip);
            LOG_ERROR("DNS resolution failed: " + std::string(hstrerror(h_errno)));
            close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }
        
        // 使用解析到的IP地址
        if (host_entry->h_addr_list[0] != nullptr) {
            memcpy(&server_addr.sin_addr, host_entry->h_addr_list[0], host_entry->h_length);
            LOG_INFO("Resolved hostname " + server_ip + " to IP address");
        } else {
            LOG_ERROR("No IP address found for hostname: " + server_ip);
            close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }
    }
    
    // 连接服务器
    if (::connect(socket_fd_, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        LOG_ERROR("Failed to connect to server: " + std::string(strerror(errno)));
        close(socket_fd_);
        socket_fd_ = -1;
        return false;
    }
    
    // 设置非阻塞模式
    setNonBlocking(true);
    
    connected_ = true;
    LOG_INFO("Connected to server " + server_ip + ":" + std::to_string(port));
    return true;
}

void ClientSocket::disconnect() {
    if (socket_fd_ >= 0) {
        close(socket_fd_);
        socket_fd_ = -1;
    }
    connected_ = false;
}

bool ClientSocket::isConnected() const {
    return connected_ && socket_fd_ >= 0;
}

bool ClientSocket::sendMessage(const chat::common::Message& msg) {
    if (!isConnected()) {
        return false;
    }
    
    std::lock_guard<std::mutex> lock(send_mutex_);
    
    std::string data = msg.serialize();
    
    // 发送消息长度前缀（4字节，网络字节序）
    uint32_t msg_length = htonl(static_cast<uint32_t>(data.length()));
    if (!sendData(reinterpret_cast<const char*>(&msg_length), sizeof(msg_length))) {
        return false;
    }
    
    // 发送消息内容
    return sendData(data.c_str(), data.length());
}

chat::common::Message* ClientSocket::receiveMessage() {
    if (!isConnected()) {
        return nullptr;
    }
    
    // 先接收消息长度（4字节）
    uint32_t msg_length = 0;
    if (!receiveData(reinterpret_cast<char*>(&msg_length), sizeof(msg_length))) {
        return nullptr;
    }
    
    msg_length = ntohl(msg_length);
    
    if (msg_length == 0 || msg_length > 1024 * 1024) { // 最大1MB
        LOG_ERROR("Invalid message length: " + std::to_string(msg_length));
        return nullptr;
    }
    
    // 接收消息内容
    std::vector<char> buffer(msg_length);
    if (!receiveData(buffer.data(), msg_length)) {
        return nullptr;
    }
    
    // 反序列化消息
    try {
        chat::common::Message* msg = new chat::common::Message(
            chat::common::Message::deserialize(buffer.data(), msg_length));
        return msg;
    } catch (...) {
        LOG_ERROR("Failed to deserialize message");
        return nullptr;
    }
}

bool ClientSocket::hasMessage() {
    if (!isConnected()) {
        return false;
    }
    
    fd_set read_fds;
    FD_ZERO(&read_fds);
    FD_SET(socket_fd_, &read_fds);
    
    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;
    
    int result = select(socket_fd_ + 1, &read_fds, nullptr, nullptr, &timeout);
    return result > 0 && FD_ISSET(socket_fd_, &read_fds);
}

bool ClientSocket::sendData(const char* data, size_t len) {
    if (!isConnected()) {
        return false;
    }
    
    size_t total_sent = 0;
    while (total_sent < len) {
        ssize_t sent = ::send(socket_fd_, data + total_sent, len - total_sent, 0);
        if (sent < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }
            LOG_ERROR("Failed to send data: " + std::string(strerror(errno)));
            connected_ = false;
            return false;
        }
        total_sent += sent;
    }
    
    return true;
}

bool ClientSocket::receiveData(char* buffer, size_t len) {
    if (!isConnected()) {
        return false;
    }
    
    size_t total_received = 0;
    while (total_received < len) {
        ssize_t received = ::recv(socket_fd_, buffer + total_received, len - total_received, 0);
        if (received < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // 非阻塞模式下没有数据可读
                return false;
            }
            LOG_ERROR("Failed to receive data: " + std::string(strerror(errno)));
            connected_ = false;
            return false;
        } else if (received == 0) {
            // 连接已关闭
            LOG_INFO("Connection closed by server");
            connected_ = false;
            return false;
        }
        total_received += received;
    }
    
    return true;
}

bool ClientSocket::setNonBlocking(bool non_blocking) {
    if (socket_fd_ < 0) {
        return false;
    }
    
    int flags = fcntl(socket_fd_, F_GETFL, 0);
    if (flags < 0) {
        return false;
    }
    
    if (non_blocking) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }
    
    return fcntl(socket_fd_, F_SETFL, flags) == 0;
}

} // namespace client
} // namespace chat

