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
    using SendMessageFunc = std::function<bool(const chat::common::Message&)>;
    using GetUserInputFunc = std::function<std::string()>;
    using LoginFunc = std::function<bool(const std::string&, const std::string&)>;
    using RegisterFunc = std::function<bool(const std::string&, const std::string&)>;
    using LogoutFunc = std::function<void()>;
    using StatusFunc = std::function<bool()>;
    using GetUsernameFunc = std::function<std::string()>;
    using IsLoggedInFunc = std::function<bool()>;
    
    CommandExecutor(ChatUI* ui, SendMessageFunc send_func);
    ~CommandExecutor();
    
    bool execute(const ParsedCommand& command);
    
    void setSendMessageFunc(SendMessageFunc func);
    void setGetUserInputFunc(GetUserInputFunc func);
    void setLoginFunc(LoginFunc func);
    void setRegisterFunc(RegisterFunc func);
    void setLogoutFunc(LogoutFunc func);
    void setStatusFunc(StatusFunc func);
    void setGetUsernameFunc(GetUsernameFunc func);
    void setIsLoggedInFunc(IsLoggedInFunc func);
    
private:
    ChatUI* ui_;
    SendMessageFunc send_message_func_;
    GetUserInputFunc get_user_input_func_;
    LoginFunc login_func_;
    RegisterFunc register_func_;
    LogoutFunc logout_func_;
    StatusFunc status_func_;
    GetUsernameFunc get_username_func_;
    IsLoggedInFunc is_logged_in_func_;
    
    bool executeLogin(const std::vector<std::string>& args);
    bool executeRegister(const std::vector<std::string>& args);
    bool executeLogout(const std::vector<std::string>& args);
    bool executeSendMessage(const std::vector<std::string>& args);
    bool executeGroupMessage(const std::vector<std::string>& args);
    bool executeCreateGroup(const std::vector<std::string>& args);
    bool executeJoinGroup(const std::vector<std::string>& args);
    bool executeLeaveGroup(const std::vector<std::string>& args);
    bool executeListGroups(const std::vector<std::string>& args);
    bool executeGroupMembers(const std::vector<std::string>& args);
    bool executeListUsers(const std::vector<std::string>& args);
    bool executeHistory(const std::vector<std::string>& args);
    bool executeWhoami(const std::vector<std::string>& args);
    bool executeHelp(const std::vector<std::string>& args);
    bool executeClear(const std::vector<std::string>& args);
    bool executeStatus(const std::vector<std::string>& args);
    
    bool isCommandAllowedWhenNotLoggedIn(CommandType type) const;
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_COMMAND_EXECUTOR_H

