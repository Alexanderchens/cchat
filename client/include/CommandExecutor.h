#ifndef CHAT_CLIENT_COMMAND_EXECUTOR_H
#define CHAT_CLIENT_COMMAND_EXECUTOR_H

#include "CommandParser.h"
#include "ClientSocket.h"
#include "ProtocolHandler.h"
#include "ChatUI.h"
#include "Message.h"
#include <string>
#include <functional>

namespace chat {
namespace client {

class CommandExecutor {
public:
    using SendMessageFunc = std::function<bool(const Message&)>;
    using GetUserInputFunc = std::function<std::string()>;
    
    CommandExecutor(ChatUI* ui, SendMessageFunc send_func);
    ~CommandExecutor();
    
    bool execute(const ParsedCommand& command);
    
    void setSendMessageFunc(SendMessageFunc func);
    void setGetUserInputFunc(GetUserInputFunc func);
    
private:
    ChatUI* ui_;
    SendMessageFunc send_message_func_;
    GetUserInputFunc get_user_input_func_;
    
    bool executeSendMessage(const std::vector<std::string>& args);
    bool executeGroupMessage(const std::vector<std::string>& args);
    bool executeCreateGroup(const std::vector<std::string>& args);
    bool executeJoinGroup(const std::vector<std::string>& args);
    bool executeLeaveGroup(const std::vector<std::string>& args);
    bool executeListGroups(const std::vector<std::string>& args);
    bool executeListUsers(const std::vector<std::string>& args);
    bool executeHelp(const std::vector<std::string>& args);
    bool executeClear(const std::vector<std::string>& args);
    bool executeStatus(const std::vector<std::string>& args);
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_COMMAND_EXECUTOR_H

