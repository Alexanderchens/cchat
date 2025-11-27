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
namespace message {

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
    
    // 手动构建JSON请求体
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
    
    // 健康检查配置（gRPC健康检查）
    json_stream << ",\"Check\":{"
                << "\"gRPC\":\"" << host << ":" << port << "\","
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

} // namespace message
} // namespace chat
