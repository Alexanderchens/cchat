#include "ClientConnection.h"
#include "Logger.h"
#include "Message.h"
#include <unistd.h>
#include <cstring>
#include <random>
#include <sstream>
#include <iomanip>
#include <vector>
#include <errno.h>

namespace chat {
namespace gateway {

ClientConnection::ClientConnection(int socket_fd)
    : socket_fd_(socket_fd)
    , connected_(true) {
    client_id_ = generateClientId();
}

ClientConnection::~ClientConnection() {
    close();
}

std::string ClientConnection::generateClientId() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    std::ostringstream oss;
    oss << "client_";
    oss << std::hex;
    for (int i = 0; i < 16; ++i) {
        oss << dis(gen);
    }
    return oss.str();
}

bool ClientConnection::sendMessage(const chat::common::Message& msg) {
    std::lock_guard<std::mutex> lock(send_mutex_);
    
    if (!connected_) {
        return false;
    }
    
    std::string data = msg.serialize();
    return sendData(data.data(), data.length());
}

std::unique_ptr<chat::common::Message> ClientConnection::receiveMessage() {
    // 先读取消息头（24字节）
    char header[24];
    if (!receiveData(header, 24)) {
        return nullptr;
    }
    
    // 解析消息头
    uint32_t from_len = *reinterpret_cast<uint32_t*>(header + 4);
    uint32_t to_len = *reinterpret_cast<uint32_t*>(header + 8);
    uint32_t content_len = *reinterpret_cast<uint32_t*>(header + 12);
    
    size_t total_len = 24 + from_len + to_len + content_len;
    std::vector<char> buffer(total_len);
    std::memcpy(buffer.data(), header, 24);
    
    // 读取消息体
    if (!receiveData(buffer.data() + 24, total_len - 24)) {
        return nullptr;
    }
    
    try {
        auto msg = std::make_unique<chat::common::Message>();
        *msg = chat::common::Message::deserialize(buffer.data(), total_len);
        return msg;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to deserialize message: " + std::string(e.what()));
        return nullptr;
    }
}

void ClientConnection::close() {
    if (connected_) {
        connected_ = false;
        if (socket_fd_ >= 0) {
            ::close(socket_fd_);
            socket_fd_ = -1;
        }
    }
}

bool ClientConnection::sendData(const char* data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = ::send(socket_fd_, data + sent, len - sent, 0);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }
            LOG_ERROR("Failed to send data: " + std::string(strerror(errno)));
            connected_ = false;
            return false;
        }
        sent += n;
    }
    return true;
}

bool ClientConnection::receiveData(char* buffer, size_t len) {
    size_t received = 0;
    while (received < len) {
        ssize_t n = ::recv(socket_fd_, buffer + received, len - received, 0);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }
            LOG_ERROR("Failed to receive data: " + std::string(strerror(errno)));
            connected_ = false;
            return false;
        }
        if (n == 0) {
            // 连接关闭
            connected_ = false;
            return false;
        }
        received += n;
    }
    return true;
}

} // namespace gateway
} // namespace chat

