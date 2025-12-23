#ifndef REDIS_COMMAND_H
#define REDIS_COMMAND_H

#include <string>
using namespace std;

class RedisCommand {
    public:
        RedisCommand();
        string processCommand(const string& command);
};

#endif 