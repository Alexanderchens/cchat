#include "CommandParser.h"
#include <sstream>
#include <algorithm>
#include <iostream>

namespace chat {
namespace client {

CommandParser::CommandParser() {
    initializeCommandMap();
}

CommandParser::~CommandParser() {
}

void CommandParser::initializeCommandMap() {
    command_map_["/login"] = CommandType::LOGIN;
    command_map_["/register"] = CommandType::REGISTER;
    command_map_["/logout"] = CommandType::LOGOUT;
    command_map_["/msg"] = CommandType::SEND_MESSAGE;
    command_map_["/m"] = CommandType::SEND_MESSAGE;
    command_map_["/group"] = CommandType::GROUP_MESSAGE;
    command_map_["/g"] = CommandType::GROUP_MESSAGE;
    command_map_["/create"] = CommandType::CREATE_GROUP;
    command_map_["/join"] = CommandType::JOIN_GROUP;
    command_map_["/leave"] = CommandType::LEAVE_GROUP;
    command_map_["/groups"] = CommandType::LIST_GROUPS;
    command_map_["/group_members"] = CommandType::GROUP_MEMBERS;
    command_map_["/members"] = CommandType::GROUP_MEMBERS;
    command_map_["/users"] = CommandType::LIST_USERS;
    command_map_["/u"] = CommandType::LIST_USERS;
    command_map_["/whoami"] = CommandType::WHOAMI;
    command_map_["/history"] = CommandType::HISTORY;
    command_map_["/h"] = CommandType::HISTORY;
    command_map_["/quit"] = CommandType::QUIT;
    command_map_["/exit"] = CommandType::QUIT;
    command_map_["/q"] = CommandType::QUIT;
    command_map_["/help"] = CommandType::HELP;
    command_map_["/h"] = CommandType::HELP;
    command_map_["/?"] = CommandType::HELP;
    command_map_["/clear"] = CommandType::CLEAR;
    command_map_["/status"] = CommandType::STATUS;
}

ParsedCommand CommandParser::parse(const std::string& input) {
    ParsedCommand cmd;
    cmd.raw_input = input;
    cmd.type = CommandType::UNKNOWN;
    
    if (input.empty() || input[0] != '/') {
        // 不是命令，可能是普通消息
        return cmd;
    }
    
    std::istringstream iss(input);
    std::string command;
    iss >> command;
    
    cmd.type = getCommandType(command);
    cmd.args = splitArgs(input);
    
    return cmd;
}

bool CommandParser::isCommand(const std::string& input) const {
    return !input.empty() && input[0] == '/';
}

CommandType CommandParser::getCommandType(const std::string& command) {
    auto it = command_map_.find(command);
    if (it != command_map_.end()) {
        return it->second;
    }
    return CommandType::UNKNOWN;
}

std::vector<std::string> CommandParser::splitArgs(const std::string& input) {
    std::vector<std::string> args;
    std::istringstream iss(input);
    std::string arg;
    
    while (iss >> arg) {
        args.push_back(arg);
    }
    
    return args;
}

std::string CommandParser::getCommandHelp(CommandType type) {
    switch (type) {
        case CommandType::LOGIN:
            return "/login <username> <password> - Login to the server";
        case CommandType::REGISTER:
            return "/register <username> <password> - Register a new user";
        case CommandType::LOGOUT:
            return "/logout - Logout from the server";
        case CommandType::SEND_MESSAGE:
            return "/msg <username> <message> - Send a private message";
        case CommandType::GROUP_MESSAGE:
            return "/group <group_id> <message> - Send a group message";
        case CommandType::CREATE_GROUP:
            return "/create <group_name> [description] - Create a new group";
        case CommandType::JOIN_GROUP:
            return "/join <group_id> - Join a group";
        case CommandType::LEAVE_GROUP:
            return "/leave <group_id> - Leave a group";
        case CommandType::LIST_GROUPS:
            return "/groups - List all groups";
        case CommandType::GROUP_MEMBERS:
            return "/group_members <group_id> - List group members";
        case CommandType::LIST_USERS:
            return "/users - List online users";
        case CommandType::HISTORY:
            return "/history <user|group_id|#group_name> [limit] - View message history";
        case CommandType::WHOAMI:
            return "/whoami - Show current user information";
        case CommandType::QUIT:
            return "/quit or /exit - Exit the client";
        case CommandType::HELP:
            return "/help - Show this help message";
        case CommandType::CLEAR:
            return "/clear - Clear the screen";
        case CommandType::STATUS:
            return "/status - Show connection status";
        default:
            return "Unknown command";
    }
}

void CommandParser::printAllHelp() {
    std::cout << "\n=== Available Commands ===" << std::endl;
    std::cout << getCommandHelp(CommandType::LOGIN) << std::endl;
    std::cout << getCommandHelp(CommandType::REGISTER) << std::endl;
    std::cout << getCommandHelp(CommandType::LOGOUT) << std::endl;
    std::cout << getCommandHelp(CommandType::SEND_MESSAGE) << std::endl;
    std::cout << getCommandHelp(CommandType::GROUP_MESSAGE) << std::endl;
    std::cout << getCommandHelp(CommandType::CREATE_GROUP) << std::endl;
    std::cout << getCommandHelp(CommandType::JOIN_GROUP) << std::endl;
    std::cout << getCommandHelp(CommandType::LEAVE_GROUP) << std::endl;
    std::cout << getCommandHelp(CommandType::LIST_GROUPS) << std::endl;
    std::cout << getCommandHelp(CommandType::GROUP_MEMBERS) << std::endl;
    std::cout << getCommandHelp(CommandType::LIST_USERS) << std::endl;
    std::cout << getCommandHelp(CommandType::HISTORY) << std::endl;
    std::cout << getCommandHelp(CommandType::WHOAMI) << std::endl;
    std::cout << getCommandHelp(CommandType::QUIT) << std::endl;
    std::cout << getCommandHelp(CommandType::HELP) << std::endl;
    std::cout << getCommandHelp(CommandType::CLEAR) << std::endl;
    std::cout << getCommandHelp(CommandType::STATUS) << std::endl;
    std::cout << "========================\n" << std::endl;
}

} // namespace client
} // namespace chat

