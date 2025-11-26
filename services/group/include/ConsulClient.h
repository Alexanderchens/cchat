#ifndef CHAT_GROUP_CONSUL_CLIENT_H
#define CHAT_GROUP_CONSUL_CLIENT_H

#include <string>

namespace chat {
namespace group {

class ConsulClient {
public:
    ConsulClient(const std::string& consul_host, int consul_port);
    ~ConsulClient();
    
    bool registerService(const std::string& service_name,
                        const std::string& service_id,
                        const std::string& host, int port);
    
private:
    std::string consul_host_;
    int consul_port_;
};

} // namespace group
} // namespace chat

#endif // CHAT_GROUP_CONSUL_CLIENT_H

