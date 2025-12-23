#include "../include/RedisCommand.h"
#include "../include/RedisDatabase.h"

#include <vector>
#include <sstream>
#include <algorithm>
using namespace std;

vector<string> parseCommand(const string& command) {
    vector<string> tokens;

    if (command.empty()) return tokens;

    if (command[0] != '*') {
        istringstream iss(command);
        string token;
        while (iss >> token) tokens.push_back(token);
        return tokens;
    }

    size_t pos = 1;
    
    size_t crlf = command.find("\r\n", pos);
    if (crlf == string::npos) return tokens;

    int numTokens = stoi(command.substr(pos, crlf - pos));
    pos = crlf + 2;

    for (int i = 0; i < numTokens; i++) {
        if (pos >= command.size() || command[pos] != '$') break;
        pos++;

        crlf = command.find("\r\n", pos);
        if (crlf == string::npos) break;
        int len = stoi(command.substr(pos, crlf - pos));
        pos = crlf + 2;

        if (pos + len > command.size()) break;
        string token = command.substr(pos, len);
        tokens.push_back(token);
        pos += len + 2;
    }
    return tokens;
}

RedisCommand::RedisCommand() {}

string RedisCommand::processCommand(const string& command) {
    auto tokens = parseCommand(command);
    if (tokens.empty()) return "-ERR Empty command\r\n";

    string cmd = tokens[0];
    transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);
    ostringstream response;
    RedisDatabase& database = RedisDatabase::getInstance();

    if (cmd == "PING") {
        response << "+PONG\r\n";
    } else if (cmd == "ECHO") {
        if (tokens.size() < 2) {
            response << "-ERR ECHO requires 1 argument\r\n";
        } else {
            response << "$" << tokens[1].size() << "\r\n" << tokens[1] << "\r\n";
        }
    } else if (cmd == "FLUSHALL") {
        database.flushAll();
        response << "+OK\r\n";
    } else if (cmd == "KEYS") {
        vector<string> keys = database.keys();
        response << "*" << keys.size() << "\r\n";
        for (const auto& key : keys) { 
            response << "$" << key.size() << "\r\n" << key << "\r\n";
        }
    } else if (cmd == "TYPE") {
        if (tokens.size() < 2) {
            response << "-ERR TYPE requires 1 argument\r\n";
        } else {
            response << "+" << database.type(tokens[1]) << "\r\n";
        }
    } else if (cmd == "DEL") {
        if (tokens.size() < 2) {
            response << "-ERR DEL requires 1 argument\r\n";
        } else {
            response << ":" << (database.del(tokens[1]) ? 1 : 0) << "\r\n";
        }
    } else if (cmd == "EXPIRE") {
        if (tokens.size() < 3) {
            response << "-ERR EXPIRE requires 2 arguments\r\n";
        } else {
            try {
                int seconds = stoi(tokens[2]);
                response << ":" << (database.expire(tokens[1], seconds) ? 1 : 0) << "\r\n";
            } catch (const exception& e) {
                response << "-ERR EXPIRE seconds must be an integer\r\n";
            }
        }
    } else if (cmd == "RENAME") {
        if (tokens.size() < 3) {
            response << "-ERR RENAME requires 2 arguments\r\n";
        } else {
            response << ":" << (database.rename(tokens[1], tokens[2]) ? 1 : 0) << "\r\n";
        }
    } else if (cmd == "SET") {
        if (tokens.size() < 3) {
            response << "-ERR SET requires 2 arguments\r\n";
        } else {
            if (database.set(tokens[1], tokens[2])) {
                response << "+OK\r\n";
            } else {
                response << "-WRONGTYPE Operation against a key holding the wrong kind of value\r\n";
            }
        }
    } else if (cmd == "GET") {
        if (tokens.size() < 2) {
            response << "-ERR GET requires 1 argument\r\n";
        } else {
            string value;
            if (database.get(tokens[1], value)) {
                response << "$" << value.size() << "\r\n" << value << "\r\n";
            } else {
                response << "$-1\r\n";
            }
        }
    } else if (cmd == "LGET") {
        if (tokens.size() < 2) {
            response << "-ERR LGET requires 1 argument\r\n";
        } else {
            vector<string> values;
            if (database.lget(tokens[1], values)) {
                response << "*" << values.size() << "\r\n";
                for (const auto& value : values) {
                    response << "$" << value.size() << "\r\n" << value << "\r\n";
                }
            } else {
                response << "*0\r\n";
            }
        }
    } else if (cmd =="LLEN") {
        if (tokens.size() < 2) {
            response << "-ERR LLEN requires 1 argument\r\n";
        } else {
            int length;
            if (database.llen(tokens[1], length)) {
                response << ":" << to_string(length) << "\r\n";
            } else {
                response << ":0\r\n";
            }
        }
    } else if (cmd =="LPUSH") {
        if (tokens.size() < 3) {
            response << "-ERR LPUSH requires at least 2 arguments\r\n";
        } else {
            vector<string> values(tokens.begin() + 2, tokens.end());
            int length;
            if (database.lpush(tokens[1], values, length)) {
                response << ":" << to_string(length) << "\r\n";
            } else {
                response << "-WRONGTYPE Operation against a key holding the wrong kind of value\r\n";
            }
        }
    } else if (cmd =="RPUSH") {
        if (tokens.size() < 3) {
            response << "-ERR RPUSH requires at least 2 arguments\r\n";
        } else {
            vector<string> values(tokens.begin() + 2, tokens.end());
            int length;
            if (database.rpush(tokens[1], values, length)) {
                response << ":" << to_string(length) << "\r\n";
            } else {
                response << "-WRONGTYPE Operation against a key holding the wrong kind of value\r\n";
            }
        }
    } else if (cmd =="LPOP") {
        if (tokens.size() < 2) {
            response << "-ERR LPOP requires 1 argument\r\n";
        } else {
            string value;
            if (database.lpop(tokens[1], value)) {
                response << "$" << value.size() << "\r\n" << value << "\r\n";
            } else {
                response << "$-1\r\n";
            }
        }
    } else if (cmd =="RPOP") {
        if (tokens.size() < 2) {
            response << "-ERR RPOP requires 1 argument\r\n";
        } else {
            string value;
            if (database.rpop(tokens[1], value)) {
                response << "$" << value.size() << "\r\n" << value << "\r\n";
            } else {
                response << "$-1\r\n";
            }
        }
    } else if (cmd =="LREM") {
        if (tokens.size() < 4) {
            response << "-ERR LREM requires 3 arguments\r\n";
        } else {
            try {
                int count = stoi(tokens[2]);
                if (database.lrem(tokens[1], tokens[3], count)) {
                    response << ":" << to_string(count) << "\r\n";
                } else {
                    response << ":-1\r\n";
                }
            } catch (const exception& e) {
                response << "-ERR LREM count must be an integer\r\n";
            }
        }
    } else if (cmd =="LSET") {
        if (tokens.size() < 4) {
            response << "-ERR LSET requires 3 arguments\r\n";
        } else {
            try {
                int index = stoi(tokens[2]);
                if (database.lset(tokens[1], index, tokens[3])) {
                    response << "+OK\r\n";
                } else {
                    response << "-ERR key doesn't exist or index out of range\r\n";
                }
            } catch (const exception& e) {
                response << "-ERR LSET index must be an integer\r\n";
            }
        }
    } else if (cmd =="LINDEX") {
        if (tokens.size() < 3) {
            response << "-ERR LINDEX requires 2 arguments\r\n";
        } else {
            try {
                string value;
                int index = stoi(tokens[2]);
                if (database.lindex(tokens[1], index, value)) {
                    response << "$" << value.size() << "\r\n" << value << "\r\n";
                } else {
                    response << "$-1\r\n";
                }
            } catch (const exception& e) {
                response << "-ERR LINDEX index must be an integer\r\n";
            }
        }
    } else if (cmd == "HSET") {
        if (tokens.size() < 4 || tokens.size() % 2 == 1) {
            response << "-ERR HSET requires an odd number of arguments (at least 3)\r\n";
        } else {
            vector<pair<string, string>> pairs;
            for (size_t i = 2; i < tokens.size(); i += 2) {
                pairs.emplace_back(tokens[i], tokens[i + 1]);
            }
            int count = 0;
            if (database.hset(tokens[1], pairs, count)) {
                response << ":" << count << "\r\n";
            } else {
                response << "-WRONGTYPE Operation against a key holding the wrong kind of value\r\n";
            }
        }
    } else if (cmd == "HGET") {
        if (tokens.size() < 3) {
            response << "-ERR HGET requires 2 arguments\r\n";
        } else {
            string value;
            if (database.hget(tokens[1], tokens[2], value)) {
                response << "$" << value.size() << "\r\n" << value << "\r\n";
            } else {
                response << "$-1\r\n";
            }
        }
    } else if (cmd == "HEXISTS") {
        if (tokens.size() < 3) {
            response << "-ERR HEXISTS requires 2 arguments\r\n";
        } else {
            response << ":" << (database.hexists(tokens[1], tokens[2]) ? 1 : 0) << "\r\n";
        }
    } else if (cmd == "HDEL") {
        if (tokens.size() < 3) {
            response << "-ERR HDEL requires at least 2 arguments\r\n";
        } else {
            vector<string> fields(tokens.begin() + 2, tokens.end());
            int count = 0;
            if (database.hdel(tokens[1], fields, count)) {
                response << ":" << count << "\r\n";
            } else {
                response << ":0\r\n";
            }
        }
    } else if (cmd == "HGETALL") {
        if (tokens.size() < 2) {
            response << "-ERR HGETALL requires 1 argument\r\n";
        } else {
            unordered_map<string, string> pairs;
            if (database.hgetall(tokens[1], pairs)) {
                response << "*" << pairs.size() * 2 << "\r\n";
                for (const auto& pair: pairs) {
                    response << "$" << pair.first.size() << "\r\n" << pair.first << "\r\n";
                    response << "$" << pair.second.size() << "\r\n" << pair.second << "\r\n";
                }
            } else {
                response << "*0\r\n";
            }
        }
    } else if (cmd == "HKEYS") {
        if (tokens.size() < 2) {
            response << "-ERR HKEYS requires 1 argument\r\n";
        } else {
            vector<string> fields;
            if (database.hkeys(tokens[1], fields)) {
                response << "*" << fields.size() << "\r\n";
                for (const auto& field: fields) {
                    response << "$" << field.size() << "\r\n" << field << "\r\n";
                }
            } else {
                response << "*0\r\n";
            }
        }
    } else if (cmd == "HVALS") {
        if (tokens.size() < 2) {
            response << "-ERR HVALS requires 1 argument\r\n";
        } else {
            vector<string> values;
            if (database.hvals(tokens[1], values)) {
                response << "*" << values.size() << "\r\n";
                for (const auto& value: values) {
                    response << "$" << value.size() << "\r\n" << value << "\r\n";
                }
            } else {
                response << "*0\r\n";
            }
        }
    } else if (cmd == "HLEN") {
        if (tokens.size() < 2) {
            response << "-ERR HLEN requires 1 argument\r\n";
        } else {
            int length;
            if (database.hlen(tokens[1], length)) {
                response << ":" << to_string(length) << "\r\n";
            } else {
                response << ":0\r\n";
            }
        }
    } else {
        response << "-ERR Unknown command\r\n";
    }

    return response.str();
}