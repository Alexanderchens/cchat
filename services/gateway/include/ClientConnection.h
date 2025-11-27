#ifndef CHAT_GATEWAY_CLIENT_CONNECTION_H
#define CHAT_GATEWAY_CLIENT_CONNECTION_H

#include <string>
#include <memory>
#include <mutex>
#include "Message.h"

namespace chat {
namespace gateway {

class Message;

class ClientConnection {
public:
    ClientConnection(int socket_fd);
    ~ClientConnection();
    
    bool sendMessage(const chat::common::Message& msg);
    std::unique_ptr<chat::common::Message> receiveMessage();
    void close();
    bool isConnected() const { return connected_; }
    
    int getSocketFd() const { return socket_fd_; }
    std::string getClientId() const { return client_id_; }
    void setClientId(const std::string& id) { client_id_ = id; }
    std::string getToken() const { return token_; }
    void setToken(const std::string& token) { token_ = token; }
    
private:
    int socket_fd_;
    std::string client_id_;
    std::string token_;
    bool connected_;
    std::mutex send_mutex_;
    
    bool sendData(const char* data, size_t len);
    bool receiveData(char* buffer, size_t len);
    std::string generateClientId();
};

} // namespace gateway
} // namespace chat

#endif // CHAT_GATEWAY_CLIENT_CONNECTION_H

