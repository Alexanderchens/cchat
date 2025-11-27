#include "ConsulClient.h"
#include "Logger.h"
#include <sstream>
#include <curl/curl.h>
#include <iostream>
#include <iomanip>

// 简单的JSON解析（避免依赖jsoncpp）
namespace {
    std::string escapeJson(const std::string& str) {
        std::ostringstream o;
        for (size_t i = 0; i < str.length(); ++i) {
            switch (str[i]) {
                case '"': o << "\\\""; break;
                case '\\': o << "\\\\"; break;
                case '\b': o << "\\b"; break;
                case '\f': o << "\\f"; break;
                case '\n': o << "\\n"; break;
                case '\r': o << "\\r"; break;
                case '\t': o << "\\t"; break;
                default:
                    if ('\x00' <= str[i] && str[i] <= '\x1f') {
                        o << "\\u" << std::hex << std::setw(4) << std::setfill('0') << (int)str[i];
                    } else {
                        o << str[i];
                    }
            }
        }
        return o.str();
    }
}

namespace chat {
namespace gateway {

ConsulClient::ConsulClient(const std::string& consul_host, int consul_port)
    : consul_host_(consul_host)
    , consul_port_(consul_port) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

ConsulClient::~ConsulClient() {
    curl_global_cleanup();
}

std::string ConsulClient::buildUrl(const std::string& path) {
    std::ostringstream oss;
    oss << "http://" << consul_host_ << ":" << consul_port_ << path;
    return oss.str();
}

struct HttpResponse {
    std::string body;
    long status_code;
};

static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

bool ConsulClient::httpRequest(const std::string& method, const std::string& url,
                               const std::string& body, std::string& response_body) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return false;
    }
    
    std::string readBuffer;
    struct curl_slist* headers = nullptr;
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    
    if (!body.empty()) {
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    }
    
    CURLcode res = curl_easy_perform(curl);
    long response_code;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
    
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    if (res == CURLE_OK && response_code >= 200 && response_code < 300) {
        response_body = readBuffer;
        return true;
    }
    
    return false;
}

bool ConsulClient::registerService(const std::string& service_name,
                                   const std::string& service_id,
                                   const std::string& host, int port,
                                   const std::vector<std::string>& tags) {
    std::string url = buildUrl("/v1/agent/service/register");
    
    // 手动构建JSON请求体（避免依赖jsoncpp）
    std::ostringstream json_stream;
    json_stream << "{"
                << "\"ID\":\"" << escapeJson(service_id) << "\","
                << "\"Name\":\"" << escapeJson(service_name) << "\","
                << "\"Address\":\"" << escapeJson(host) << "\","
                << "\"Port\":" << port;
    
    // 添加标签
    if (!tags.empty()) {
        json_stream << ",\"Tags\":[";
        for (size_t i = 0; i < tags.size(); ++i) {
            if (i > 0) json_stream << ",";
            json_stream << "\"" << escapeJson(tags[i]) << "\"";
        }
        json_stream << "]";
    }
    
    // 健康检查配置（HTTP健康检查）
    json_stream << ",\"Check\":{"
                << "\"HTTP\":\"http://" << escapeJson(host) << ":" << port << "/health\","
                << "\"Interval\":\"10s\","
                << "\"Timeout\":\"3s\","
                << "\"DeregisterCriticalServiceAfter\":\"30s\""
                << "}";
    
    json_stream << "}";
    
    std::string json_body = json_stream.str();
    std::string response;
    bool success = httpRequest("PUT", url, json_body, response);
    
    if (success) {
        LOG_INFO("Successfully registered service: " + service_name + " (" + service_id + ") at " + host + ":" + std::to_string(port));
    } else {
        LOG_ERROR("Failed to register service: " + service_name + " (" + service_id + "), response: " + response);
    }
    
    return success;
}

bool ConsulClient::deregisterService(const std::string& service_id) {
    std::string url = buildUrl("/v1/agent/service/deregister/" + service_id);
    
    std::string response;
    bool success = httpRequest("PUT", url, "", response);
    
    if (success) {
        LOG_INFO("Successfully deregistered service: " + service_id);
    } else {
        LOG_ERROR("Failed to deregister service: " + service_id);
    }
    
    return success;
}

std::vector<ServiceInstance> ConsulClient::discoverService(const std::string& service_name) {
    std::vector<ServiceInstance> instances;
    std::string url = buildUrl("/v1/health/service/" + service_name + "?passing=true");
    
    std::string response;
    if (!httpRequest("GET", url, "", response)) {
        LOG_WARN("Failed to discover service: " + service_name + " (Consul may not be running, using default endpoint)");
        return instances;
    }
    
    // 简单的JSON解析（手动解析，避免依赖jsoncpp）
    // Consul返回的格式: [{"Service":{"ID":"...","Service":"...","Address":"...","Port":...},"Checks":[...]}]
    // 这里使用简单的字符串匹配来提取信息
    
    size_t pos = 0;
    while ((pos = response.find("\"Service\"", pos)) != std::string::npos) {
        ServiceInstance instance;
        instance.service_name = service_name;
        instance.healthy = true; // passing=true 参数确保只返回健康的实例
        
        // 提取Service ID
        size_t id_pos = response.find("\"ID\"", pos);
        if (id_pos != std::string::npos) {
            size_t id_start = response.find("\"", id_pos + 4) + 1;
            size_t id_end = response.find("\"", id_start);
            if (id_end != std::string::npos) {
                instance.service_id = response.substr(id_start, id_end - id_start);
            }
        }
        
        // 提取Address
        size_t addr_pos = response.find("\"Address\"", pos);
        if (addr_pos != std::string::npos) {
            size_t addr_start = response.find("\"", addr_pos + 9) + 1;
            size_t addr_end = response.find("\"", addr_start);
            if (addr_end != std::string::npos) {
                instance.address = response.substr(addr_start, addr_end - addr_start);
            }
        }
        
        // 提取Port
        size_t port_pos = response.find("\"Port\"", pos);
        if (port_pos != std::string::npos) {
            size_t port_start = response.find(":", port_pos) + 1;
            size_t port_end = response.find_first_of(",}", port_start);
            if (port_end != std::string::npos) {
                std::string port_str = response.substr(port_start, port_end - port_start);
                instance.port = std::stoi(port_str);
            }
        }
        
        // 提取Tags
        size_t tags_pos = response.find("\"Tags\"", pos);
        if (tags_pos != std::string::npos && tags_pos < pos + 500) { // 在合理范围内
            size_t array_start = response.find("[", tags_pos);
            if (array_start != std::string::npos) {
                size_t array_end = response.find("]", array_start);
                if (array_end != std::string::npos) {
                    std::string tags_str = response.substr(array_start + 1, array_end - array_start - 1);
                    size_t tag_start = 0;
                    while ((tag_start = tags_str.find("\"", tag_start)) != std::string::npos) {
                        size_t tag_end = tags_str.find("\"", tag_start + 1);
                        if (tag_end != std::string::npos) {
                            instance.tags.push_back(tags_str.substr(tag_start + 1, tag_end - tag_start - 1));
                            tag_start = tag_end + 1;
                        } else {
                            break;
                        }
                    }
                }
            }
        }
        
        if (!instance.service_id.empty() && !instance.address.empty() && instance.port > 0) {
            instances.push_back(instance);
        }
        
        pos += 10; // 移动到下一个可能的Service
    }
    
    LOG_INFO("Discovered " + std::to_string(instances.size()) + " instances of service: " + service_name);
    return instances;
}

bool ConsulClient::checkServiceHealth(const std::string& service_id) {
    std::string url = buildUrl("/v1/health/service/" + service_id + "?passing=true");
    
    std::string response;
    if (!httpRequest("GET", url, "", response)) {
        return false;
    }
    
    // 简单的检查：如果响应包含Service ID，说明服务健康
    return response.find("\"ID\"") != std::string::npos && 
           response.find(service_id) != std::string::npos;
}

} // namespace gateway
} // namespace chat

