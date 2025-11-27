#include "CommandExecutor.h"
#include "ProtocolHandler.h"
#include "Logger.h"
#include <sstream>

namespace chat {
namespace client {

CommandExecutor::CommandExecutor(ChatUI* ui, SendMessageFunc send_func)
    : ui_(ui)
    , send_message_func_(send_func) {
}

CommandExecutor::~CommandExecutor() {
}

void CommandExecutor::setSendMessageFunc(SendMessageFunc func) {
    send_message_func_ = func;
}

void CommandExecutor::setGetUserInputFunc(GetUserInputFunc func) {
    get_user_input_func_ = func;
}

void CommandExecutor::setLoginFunc(LoginFunc func) {
    login_func_ = func;
}

void CommandExecutor::setRegisterFunc(RegisterFunc func) {
    register_func_ = func;
}

void CommandExecutor::setLogoutFunc(LogoutFunc func) {
    logout_func_ = func;
}

void CommandExecutor::setStatusFunc(StatusFunc func) {
    status_func_ = func;
}

void CommandExecutor::setGetUsernameFunc(GetUsernameFunc func) {
    get_username_func_ = func;
}

void CommandExecutor::setIsLoggedInFunc(IsLoggedInFunc func) {
    is_logged_in_func_ = func;
}

bool CommandExecutor::isCommandAllowedWhenNotLoggedIn(CommandType type) const {
    switch (type) {
        case CommandType::HELP:
        case CommandType::LOGIN:
        case CommandType::REGISTER:
        case CommandType::CLEAR:
        case CommandType::STATUS:
        case CommandType::QUIT:
            return true;
        default:
            return false;
    }
}

bool CommandExecutor::execute(const ParsedCommand& command) {
    // 检查是否已登录，如果未登录且命令不在允许列表中，则拒绝
    bool logged_in = is_logged_in_func_ ? is_logged_in_func_() : false;
    if (!logged_in && !isCommandAllowedWhenNotLoggedIn(command.type)) {
        ui_->displayError("Please login first. Use /login <username> <password>");
        return true;
    }
    
    switch (command.type) {
        case CommandType::LOGIN:
            return executeLogin(command.args);
        case CommandType::REGISTER:
            return executeRegister(command.args);
        case CommandType::LOGOUT:
            return executeLogout(command.args);
        case CommandType::SEND_MESSAGE:
            return executeSendMessage(command.args);
        case CommandType::GROUP_MESSAGE:
            return executeGroupMessage(command.args);
        case CommandType::CREATE_GROUP:
            return executeCreateGroup(command.args);
        case CommandType::JOIN_GROUP:
            return executeJoinGroup(command.args);
        case CommandType::LEAVE_GROUP:
            return executeLeaveGroup(command.args);
        case CommandType::LIST_GROUPS:
            return executeListGroups(command.args);
        case CommandType::GROUP_MEMBERS:
            return executeGroupMembers(command.args);
        case CommandType::LIST_USERS:
            return executeListUsers(command.args);
        case CommandType::HISTORY:
            return executeHistory(command.args);
        case CommandType::WHOAMI:
            return executeWhoami(command.args);
        case CommandType::HELP:
            return executeHelp(command.args);
        case CommandType::CLEAR:
            return executeClear(command.args);
        case CommandType::STATUS:
            return executeStatus(command.args);
        case CommandType::QUIT:
            return false; // 返回false表示退出
        default:
            ui_->displayError("Unknown command. Type /help for help.");
            return true;
    }
}

bool CommandExecutor::executeLogin(const std::vector<std::string>& args) {
    if (args.size() < 3) {
        ui_->displayError("Usage: /login <username> <password>");
        return true;
    }
    
    std::string username = args[1];
    std::string password = args[2];
    
    // 调用ChatClient的login方法
    if (login_func_) {
        return login_func_(username, password);
    } else {
        ui_->displayError("Login function not set");
        return false;
    }
}

bool CommandExecutor::executeRegister(const std::vector<std::string>& args) {
    if (args.size() < 3) {
        ui_->displayError("Usage: /register <username> <password>");
        return true;
    }
    
    std::string username = args[1];
    std::string password = args[2];
    
    // 调用ChatClient的registerUser方法
    if (register_func_) {
        return register_func_(username, password);
    } else {
        ui_->displayError("Register function not set");
        return false;
    }
}

bool CommandExecutor::executeLogout(const std::vector<std::string>& args) {
    // 调用ChatClient的logout方法
    if (logout_func_) {
        logout_func_();
        ui_->displayInfo("Logged out successfully");
        return true;
    } else {
        ui_->displayError("Logout function not set");
        return false;
    }
}

bool CommandExecutor::executeSendMessage(const std::vector<std::string>& args) {
    if (args.size() < 3) {
        ui_->displayError("Usage: /msg <username> <message>");
        return true;
    }
    
    std::string to_user = args[1];
    std::ostringstream oss;
    for (size_t i = 2; i < args.size(); ++i) {
        if (i > 2) oss << " ";
        oss << args[i];
    }
    std::string content = oss.str();
    
    chat::common::Message msg = ProtocolHandler::createPrivateMessage(to_user, content);
    // 设置当前用户名（如果已登录）
    if (get_username_func_) {
        std::string username = get_username_func_();
        if (!username.empty()) {
            msg.setFrom(username);
        }
    }
    
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeGroupMessage(const std::vector<std::string>& args) {
    if (args.size() < 3) {
        ui_->displayError("Usage: /group <group_id> <message>");
        return true;
    }
    
    std::string group_id = args[1];
    std::ostringstream oss;
    for (size_t i = 2; i < args.size(); ++i) {
        if (i > 2) oss << " ";
        oss << args[i];
    }
    std::string content = oss.str();
    
    chat::common::Message msg = ProtocolHandler::createGroupMessage(group_id, content);
    // 设置当前用户名（如果已登录）
    if (get_username_func_) {
        std::string username = get_username_func_();
        if (!username.empty()) {
            msg.setFrom(username);
        }
    }
    
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeCreateGroup(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        ui_->displayError("Usage: /create <group_name> [description]");
        return true;
    }
    
    std::string group_name = args[1];
    std::string description = args.size() > 2 ? args[2] : "";
    
    chat::common::Message msg = ProtocolHandler::createGroupCreateRequest(group_name, description);
    // 设置当前用户名（如果已登录）
    if (get_username_func_) {
        std::string username = get_username_func_();
        if (!username.empty()) {
            msg.setFrom(username);
        }
    }
    
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeJoinGroup(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        ui_->displayError("Usage: /join <group_id>");
        return true;
    }
    
    chat::common::Message msg = ProtocolHandler::createGroupJoinRequest(args[1]);
    // 设置当前用户名（如果已登录）
    if (get_username_func_) {
        std::string username = get_username_func_();
        if (!username.empty()) {
            msg.setFrom(username);
        }
    }
    
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeLeaveGroup(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        ui_->displayError("Usage: /leave <group_id>");
        return true;
    }
    
    chat::common::Message msg = ProtocolHandler::createGroupLeaveRequest(args[1]);
    // 设置当前用户名（如果已登录）
    if (get_username_func_) {
        std::string username = get_username_func_();
        if (!username.empty()) {
            msg.setFrom(username);
        }
    }
    
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeListGroups(const std::vector<std::string>& args) {
    chat::common::Message msg = ProtocolHandler::createGroupListRequest();
    // 设置当前用户名（如果已登录）
    if (get_username_func_) {
        std::string username = get_username_func_();
        if (!username.empty()) {
            msg.setFrom(username);
        }
    }
    
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeListUsers(const std::vector<std::string>& args) {
    chat::common::Message msg = ProtocolHandler::createUserListRequest();
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeHelp(const std::vector<std::string>& args) {
    CommandParser::printAllHelp();
    return true;
}

bool CommandExecutor::executeClear(const std::vector<std::string>& args) {
    ui_->clearScreen();
    ui_->refresh();
    return true;
}

bool CommandExecutor::executeStatus(const std::vector<std::string>& args) {
    if (status_func_) {
        return status_func_();
    } else {
        ui_->displayInfo("Status function not set");
        return false;
    }
}

bool CommandExecutor::executeGroupMembers(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        ui_->displayError("Usage: /group_members <group_id>");
        return true;
    }
    
    std::string group_id = args[1];
    
    // 设置from字段为当前用户名
    std::string from_user;
    if (get_username_func_) {
        from_user = get_username_func_();
    }
    
    chat::common::Message msg = ProtocolHandler::createGroupMembersRequest(group_id);
    if (!from_user.empty()) {
        msg.setFrom(from_user);
    }
    
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeWhoami(const std::vector<std::string>& args) {
    if (get_username_func_) {
        std::string username = get_username_func_();
        if (!username.empty()) {
            ui_->displaySystemMessage("Current user: " + username);
        } else {
            ui_->displaySystemMessage("Not logged in");
        }
    } else {
        ui_->displaySystemMessage("Not logged in");
    }
    return true;
}

bool CommandExecutor::executeHistory(const std::vector<std::string>& args) {
    std::string target_user;
    std::string group_id;
    std::string group_name;
    int limit = 50; // 默认50条
    
    // 解析参数: /history [user|group_id|#group_name|@username] [limit]
    if (args.size() >= 2) {
        std::string target = args[1];
        if (target.empty()) {
            ui_->displayError("Usage: /history <user|group_id|#group_name> [limit]");
            return true;
        }
        
        if (target[0] == '#') {
            group_name = target.substr(1);
        } else if (target[0] == '@') {
            target_user = target.substr(1);
        } else if (target.rfind("group_", 0) == 0) {
            group_id = target;
        } else {
            // 无前缀时，既视为用户名，也作为群组名称候选
            target_user = target;
            group_name = target;
        }
    } else {
        ui_->displayError("Usage: /history <user|group_id|#group_name> [limit]");
        ui_->displayInfo("提示: 使用#群组名即可直接按名称检索，或用@username强制按私聊查询。");
        return true;
    }
    
    if (args.size() >= 3) {
        limit = std::stoi(args[2]);
        if (limit <= 0 || limit > 500) {
            limit = 50; // 限制在1-500之间
        }
    }
    
    // 设置from字段为当前用户名
    std::string from_user;
    if (get_username_func_) {
        from_user = get_username_func_();
    }
    
    chat::common::Message msg = ProtocolHandler::createHistoryRequest(target_user, group_id, limit, group_name);
    if (!from_user.empty()) {
        msg.setFrom(from_user);
    }
    
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

} // namespace client
} // namespace chat

