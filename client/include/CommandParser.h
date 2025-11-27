#ifndef CHAT_CLIENT_COMMAND_PARSER_H
#define CHAT_CLIENT_COMMAND_PARSER_H

#include <string>
#include <vector>
#include <map>

namespace chat {
namespace client {

enum class CommandType {
    UNKNOWN,
    LOGIN,             // /login <username> <password>
    REGISTER,          // /register <username> <password>
    LOGOUT,            // /logout
    SEND_MESSAGE,      // /msg <user> <message>
    GROUP_MESSAGE,      // /group <group_id> <message>
    CREATE_GROUP,      // /create <group_name> [description]
    JOIN_GROUP,        // /join <group_id>
    LEAVE_GROUP,       // /leave <group_id>
    LIST_GROUPS,       // /groups
    GROUP_MEMBERS,     // /group_members <group_id>
    LIST_USERS,        // /users
    HISTORY,           // /history [user|group_id] [limit]
    WHOAMI,            // /whoami
    QUIT,              // /quit or /exit
    HELP,              // /help
    CLEAR,             // /clear
    STATUS             // /status
};

struct ParsedCommand {
    CommandType type;
    std::vector<std::string> args;
    std::string raw_input;
};

class CommandParser {
public:
    CommandParser();
    ~CommandParser();
    
    ParsedCommand parse(const std::string& input);
    bool isCommand(const std::string& input) const;
    
    static std::string getCommandHelp(CommandType type);
    static void printAllHelp();
    
private:
    std::map<std::string, CommandType> command_map_;
    
    void initializeCommandMap();
    CommandType getCommandType(const std::string& command);
    std::vector<std::string> splitArgs(const std::string& input);
};

} // namespace client
} // namespace chat

#endif // CHAT_CLIENT_COMMAND_PARSER_H

