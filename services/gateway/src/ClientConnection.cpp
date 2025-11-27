#include "ClientConnection.h"
#include "Logger.h"
#include "Message.h"
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>  // For htonl/ntohl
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
    , connected_(true)
    , token_("") {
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
    
    // 发送消息长度前缀（4字节，网络字节序）
    uint32_t msg_length = htonl(static_cast<uint32_t>(data.length()));
    if (!sendData(reinterpret_cast<const char*>(&msg_length), sizeof(msg_length))) {
        return false;
    }
    
    // 发送消息内容
    return sendData(data.data(), data.length());
}

std::unique_ptr<chat::common::Message> ClientConnection::receiveMessage() {
    // 先接收消息长度前缀（4字节，网络字节序）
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
    
    try {
        auto msg = std::make_unique<chat::common::Message>();
        *msg = chat::common::Message::deserialize(buffer.data(), msg_length);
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

