#include "ConnectionManager.h"
#include "ClientConnection.h"
#include "Logger.h"
#include <algorithm>

namespace chat {
namespace gateway {

ConnectionManager& ConnectionManager::getInstance() {
    static ConnectionManager instance;
    return instance;
}

void ConnectionManager::addConnection(std::shared_ptr<ClientConnection> conn) {
    std::lock_guard<std::mutex> lock(connections_mutex_);
    connections_[conn->getClientId()] = conn;
    LOG_INFO("Connection added: " + conn->getClientId());
}

void ConnectionManager::removeConnection(const std::string& client_id) {
    std::lock_guard<std::mutex> lock(connections_mutex_);
    auto it = connections_.find(client_id);
    if (it != connections_.end()) {
        connections_.erase(it);
        LOG_INFO("Connection removed: " + client_id);
    }
}

std::shared_ptr<ClientConnection> ConnectionManager::getConnection(const std::string& client_id) {
    std::lock_guard<std::mutex> lock(connections_mutex_);
    auto it = connections_.find(client_id);
    if (it != connections_.end()) {
        return it->second;
    }
    return nullptr;
}

std::vector<std::shared_ptr<ClientConnection>> ConnectionManager::getAllConnections() {
    std::lock_guard<std::mutex> lock(connections_mutex_);
    std::vector<std::shared_ptr<ClientConnection>> result;
    for (const auto& pair : connections_) {
        result.push_back(pair.second);
    }
    return result;
}

void ConnectionManager::broadcastMessage(const chat::common::Message& msg,
                                        const std::vector<std::string>& exclude_ids) {
    std::lock_guard<std::mutex> lock(connections_mutex_);
    
    for (const auto& pair : connections_) {
        // 跳过排除的连接
        if (std::find(exclude_ids.begin(), exclude_ids.end(), pair.first) != exclude_ids.end()) {
            continue;
        }
        
        if (pair.second->isConnected()) {
            pair.second->sendMessage(msg);
        }
    }
}

} // namespace gateway
} // namespace chat

