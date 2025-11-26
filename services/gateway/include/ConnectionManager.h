#ifndef CHAT_GATEWAY_CONNECTION_MANAGER_H
#define CHAT_GATEWAY_CONNECTION_MANAGER_H

#include <string>
#include <map>
#include <vector>
#include <memory>
#include <mutex>
#include "Message.h"

namespace chat {
namespace gateway {

class ClientConnection;
class Message;

class ConnectionManager {
public:
    static ConnectionManager& getInstance();
    
    void addConnection(std::shared_ptr<ClientConnection> conn);
    void removeConnection(const std::string& client_id);
    std::shared_ptr<ClientConnection> getConnection(const std::string& client_id);
    std::vector<std::shared_ptr<ClientConnection>> getAllConnections();
    
    void broadcastMessage(const chat::common::Message& msg, 
                         const std::vector<std::string>& exclude_ids = {});
    
private:
    ConnectionManager() = default;
    ~ConnectionManager() = default;
    ConnectionManager(const ConnectionManager&) = delete;
    ConnectionManager& operator=(const ConnectionManager&) = delete;
    
    std::map<std::string, std::shared_ptr<ClientConnection>> connections_;
    std::mutex connections_mutex_;
};

} // namespace gateway
} // namespace chat

#endif // CHAT_GATEWAY_CONNECTION_MANAGER_H

