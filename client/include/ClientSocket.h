#ifndef CHAT_CLIENT_SOCKET_H
#define CHAT_CLIENT_SOCKET_H

#include "Message.h"
#include <string>
#include <mutex>
#include <cstdint>

namespace chat {
namespace client {

class ClientSocket {
public:
    ClientSocket();
    ~ClientSocket();
    
    bool connect(const std::string& server_ip, int port);
    void disconnect();
    bool isConnected() const;
    
    bool sendMessage(const chat::common::Message& msg);
    chat::common::Message* receiveMessage();  // 阻塞接收
    bool hasMessage();          // 非阻塞检查
    
private:
    int socket_fd_;
    bool connected_;
    std::string server_ip_;
    int server_port_;
    std::mutex send_mutex_;
    
    bool sendData(const char* data, size_t len);
    bool receiveData(char* buffer, size_t len);
    bool setNonBlocking(bool non_blocking);
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_SOCKET_H

