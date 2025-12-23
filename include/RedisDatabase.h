#ifndef REDIS_DATABASE_H
#define REDIS_DATABASE_H

#include <string>
#include <mutex>
#include <vector>
#include <chrono>
#include <unordered_map>
using namespace std;

class RedisDatabase {
    private:
        RedisDatabase() = default;
        ~RedisDatabase() = default;
        RedisDatabase(const RedisDatabase&) = delete;
        RedisDatabase& operator=(const RedisDatabase&) = delete;
        mutex db_mutex;
        unordered_map<string, string> kv_store;
        unordered_map<string, vector<string>> kl_store;
        unordered_map<string, unordered_map<string, string>> kh_store;
        unordered_map<string, chrono::steady_clock::time_point> key_expiry;
    
    public:
        static RedisDatabase& getInstance();
        // Persistence methods
        bool dump(const string& filename);
        bool load(const string& filename);
        // Basic commands
        void flushAll();
        void purge();
        vector<string> keys();
        string type(const string& key);
        bool del(const string& key);
        bool expire(const string& key, int seconds);
        bool rename(const string& oldKey, const string& newKey);
        // Key-Value commands
        bool set(const string& key, const string& value);
        bool get(const string& key, string& value);
        // List commands
        bool lget(const string& key, vector<string>& values);
        bool llen(const string& key, int& length);
        bool lpush(const string& key, const vector<string>& values, int& length);
        bool rpush(const string& key, const vector<string>& values, int& length);
        bool lpop(const string& key, string& value);
        bool rpop(const string& key, string& value);
        bool lrem(const string& key, const string& value, int& count);
        bool lset(const string& key, const int index, const string& value);
        bool lindex(const string& key, const int index, string& value);
        // Hash commands
        bool hset(const string& key, const vector<pair<string, string>>& pairs, int& count);
        bool hget(const string& key, const string& field, string& value);
        bool hexists(const string& key, const string& field);
        bool hdel(const string& key, const vector<string>& fields, int& count);
        bool hgetall(const string& key, unordered_map<string, string>& pairs);
        bool hkeys(const string& key, vector<string>& fields);
        bool hvals(const string& key, vector<string>& values);
        bool hlen(const string& key, int& length);
};

#endif