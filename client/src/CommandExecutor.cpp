#include "CommandExecutor.h"
#include "ProtocolHandler.h"
#include "../common/include/Logger.h"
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

bool CommandExecutor::execute(const ParsedCommand& command) {
    switch (command.type) {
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
        case CommandType::LIST_USERS:
            return executeListUsers(command.args);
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
    
    Message msg = ProtocolHandler::createPrivateMessage(to_user, content);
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
    
    Message msg = ProtocolHandler::createGroupMessage(group_id, content);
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
    
    Message msg = ProtocolHandler::createGroupCreateRequest(group_name, description);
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
    
    Message msg = ProtocolHandler::createGroupJoinRequest(args[1]);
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
    
    Message msg = ProtocolHandler::createGroupLeaveRequest(args[1]);
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeListGroups(const std::vector<std::string>& args) {
    Message msg = ProtocolHandler::createGroupListRequest();
    if (send_message_func_) {
        return send_message_func_(msg);
    }
    
    return false;
}

bool CommandExecutor::executeListUsers(const std::vector<std::string>& args) {
    Message msg = ProtocolHandler::createUserListRequest();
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
    ui_->displayInfo("Status command - implementation pending");
    return true;
}

} // namespace client
} // namespace chat

