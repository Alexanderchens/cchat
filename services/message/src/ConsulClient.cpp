#include "ConsulClient.h"
#include "Logger.h"

namespace chat {
namespace message {

ConsulClient::ConsulClient(const std::string& consul_host, int consul_port)
    : consul_host_(consul_host)
    , consul_port_(consul_port) {
}

ConsulClient::~ConsulClient() {
}

bool ConsulClient::registerService(const std::string& service_name,
                                   const std::string& service_id,
                                   const std::string& host, int port) {
    // TODO: 实现Consul服务注册
    LOG_INFO("Registering service: " + service_name + " (" + service_id + ")");
    return true;
}

} // namespace message
} // namespace chat

