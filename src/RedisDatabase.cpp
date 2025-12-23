#include "../include/RedisDatabase.h"

#include <mutex>
#include <fstream>
#include <sstream>
#include <algorithm>
using namespace std;

RedisDatabase& RedisDatabase::getInstance() {
    static RedisDatabase instance;
    return instance;
}

bool RedisDatabase::dump(const string& filename) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    ofstream ofs(filename, ios::binary);
    if (!ofs) return false;

    for (const auto& kv: kv_store) {
        ofs << "K " << kv.first << " " << kv.second << "\n";
    }

    for (const auto& kl: kl_store) {
        ofs << "L " << kl.first;
        for (const auto& item: kl.second) {
            ofs << " " << item;
        }
        ofs << "\n";
    }

    for (const auto& kh: kh_store) {
        ofs << "H " << kh.first;
        for (const auto& field: kh.second) {
            ofs << " " << field.first << ":" << field.second;
        }
        ofs << "\n";
    }

    return true;
}

bool RedisDatabase::load(const string& filename) {
    lock_guard<mutex> lock(db_mutex);

    ifstream ifs(filename, ios::binary);
    if (!ifs) return false;

    kv_store.clear();
    kl_store.clear();
    kh_store.clear();

    string line;
    while (getline(ifs, line)) {
        if (line.empty()) continue;
        istringstream iss(line);
        char type;
        iss >> type;
        if (type == 'K') {
            string key, value;
            iss >> key >> value;
            kv_store[key] = value;
        } else if (type == 'L') {
            string key;
            iss >> key;
            string item;
            vector<string> items;
            while (iss >> item) {
                items.push_back(item);
            }
            kl_store[key] = items;
        } else if (type == 'H') {
            string key;
            iss >> key;
            string field;
            unordered_map<string, string> hash;
            while (iss >> field) {
                size_t pos = field.find(':');
                if (pos != string::npos) {
                    string first = field.substr(0, pos);
                    string second = field.substr(pos + 1);
                    hash[first] = second;
                }
            }
            kh_store[key] = hash;
        }
    }
    return true;
}

void RedisDatabase::flushAll() {
    lock_guard<mutex> lock(db_mutex);
    kv_store.clear();
    kl_store.clear();
    kh_store.clear();
    key_expiry.clear();
}

void RedisDatabase::purge() {
    auto now = chrono::steady_clock::now();
    for (auto it = key_expiry.begin(); it != key_expiry.end(); ) {
        if (it->second <= now) {
            const string& key = it->first;
            kv_store.erase(key);
            kl_store.erase(key);
            kh_store.erase(key);
            it = key_expiry.erase(it);
        } else {
            ++it;
        }
    }
}

vector<string> RedisDatabase::keys() {
    lock_guard<mutex> lock(db_mutex);
    purge();

    vector<string> result;

    for (const auto& kv: kv_store) {
        result.push_back(kv.first);
    }

    for (const auto& kl: kl_store) {
        result.push_back(kl.first);
    }

    for (const auto& kh: kh_store) {
        result.push_back(kh.first);
    }

    return result;
}

string RedisDatabase::type(const string& key) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kv_store.count(key) > 0) return "string";
    if (kl_store.count(key) > 0) return "list";
    if (kh_store.count(key) > 0) return "hash";
    return "none";
}

bool RedisDatabase::del(const string& key) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    bool erased = false;
    erased |= (kv_store.erase(key) > 0);
    erased |= (kl_store.erase(key) > 0);
    erased |= (kh_store.erase(key) > 0);

    return erased;
}

bool RedisDatabase::expire(const string& key, int seconds) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    bool exists = false;
    exists |= (kv_store.count(key) > 0);
    exists |= (kl_store.count(key) > 0);
    exists |= (kh_store.count(key) > 0);

    if (!exists || seconds <= 0) return false;
    key_expiry[key] = chrono::steady_clock::now() + chrono::seconds(seconds);

    return true;
}

bool RedisDatabase::rename(const string& oldKey, const string& newKey) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    bool found = false;
    if (kv_store.count(oldKey) > 0) {
        kv_store[newKey] = kv_store[oldKey];
        kv_store.erase(oldKey);
        found = true;
    } else if (kl_store.count(oldKey) > 0) {
        kl_store[newKey] = kl_store[oldKey];
        kl_store.erase(oldKey);
        found = true;
    } else if (kh_store.count(oldKey) > 0) {
        kh_store[newKey] = kh_store[oldKey];
        kh_store.erase(oldKey);
        found = true;
    }

    if (key_expiry.count(oldKey) > 0) {
        key_expiry[newKey] = key_expiry[oldKey];
        key_expiry.erase(oldKey);
        found = true;
    }
    
    return found;
}

bool RedisDatabase::set(const string& key, const string& value) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    string t;
    if (kv_store.count(key) > 0) {
        t = "string";
    } else if (kl_store.count(key) > 0) {
        t = "list";
    } else if (kh_store.count(key) > 0) {
        t = "hash";
    } else {
        t = "none";
    }
    if (t != "none" && t != "string") return false;

    kv_store[key] = value;
    return true;
}

bool RedisDatabase::get(const string& key, string& value) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kv_store.count(key) > 0) {
        value = kv_store[key];
        return true;
    }
    return false;
}

bool RedisDatabase::lget(const string& key, vector<string>& values) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kl_store.count(key) > 0) {
        values = kl_store[key];
        return true;
    }
    return false;
}

bool RedisDatabase::llen(const string& key, int& length) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kl_store.count(key) > 0) {
        length = kl_store[key].size();
        return true;
    }
    return false;
}

bool RedisDatabase::lpush(const string& key, const vector<string>& values, int& length) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    string t;
    if (kv_store.count(key) > 0) {
        t = "string";
    } else if (kl_store.count(key) > 0) {
        t = "list";
    } else if (kh_store.count(key) > 0) {
        t = "hash";
    } else {
        t = "none";
    }
    if (t != "none" && t != "list") return false;

    auto& list = kl_store[key];
    list.insert(list.begin(), values.rbegin(), values.rend());
    length = list.size();
    return true;
}

bool RedisDatabase::rpush(const string& key, const vector<string>& values, int& length) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    string t;
    if (kv_store.count(key) > 0) {
        t = "string";
    } else if (kl_store.count(key) > 0) {
        t = "list";
    } else if (kh_store.count(key) > 0) {
        t = "hash";
    } else {
        t = "none";
    }
    if (t != "none" && t != "list") return false;

    auto& list = kl_store[key];
    list.insert(list.end(), values.begin(), values.end());
    length = list.size();
    return true;
}

bool RedisDatabase::lpop(const string& key, string& value) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kl_store.count(key) > 0 && !kl_store[key].empty()) {
        value = kl_store[key].front();
        kl_store[key].erase(kl_store[key].begin());
        return true;
    }
    return false;
}

bool RedisDatabase::rpop(const string& key, string& value) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kl_store.count(key) > 0 && !kl_store[key].empty()) {
        value = kl_store[key].back();
        kl_store[key].pop_back();
        return true;
    }
    return false;
}

bool RedisDatabase::lrem(const string& key, const string& value, int& count) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kl_store.count(key) > 0) {
        auto& list = kl_store[key];
        if (count == 0) {
            auto new_end = remove(list.begin(), list.end(), value);
            count = distance(new_end, list.end());
            list.erase(new_end, list.end());
        } else if (count > 0) {
            int removed = 0;
            for (auto it = list.begin(); it != list.end() && removed < count; ) {
                if (*it == value) {
                    it = list.erase(it);
                    ++removed;
                } else {
                    ++it;
                }
            }
            count = removed;
        } else {
            int removed = 0;
            for (auto it = list.end(); it != list.begin() && removed < -count; ) {
                --it;
                if (*it == value) {
                    it = list.erase(it);
                    ++removed;
                }
            }
            count = removed;
        }
        return true;
    }
    return false;
}

bool RedisDatabase::lset(const string& key, const int index, const string& value) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kl_store.count(key) > 0) {
        auto& list = kl_store[key];
        int adjustedIndex = index >= 0 ? index : list.size() + index;
        if (adjustedIndex >= 0 && adjustedIndex < static_cast<int>(list.size())) {
            list[adjustedIndex] = value;
            return true;
        }
    }
    return false;
}

bool RedisDatabase::lindex(const string& key, const int index, string& value) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kl_store.count(key) > 0) {
        auto& list = kl_store[key];
        int adjustedIndex = index >= 0 ? index : list.size() + index;
        if (adjustedIndex >= 0 && adjustedIndex < static_cast<int>(list.size())) {
            value = list[adjustedIndex];
            return true;
        }
    }
    return false;
}

bool RedisDatabase::hset(const string& key, const vector<pair<string, string>>& pairs, int& count) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    string t;
    if (kv_store.count(key) > 0) {
        t = "string";
    } else if (kl_store.count(key) > 0) {
        t = "list";
    } else if (kh_store.count(key) > 0) {
        t = "hash";
    } else {
        t = "none";
    }
    if (t != "none" && t != "hash") return false;

    for (const auto& p : pairs) {
        if (kh_store[key].count(p.first) == 0) count++;
        kh_store[key][p.first] = p.second;
    }
    return true;
}

bool RedisDatabase::hget(const string& key, const string& field, string& value) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kh_store.count(key) > 0 && kh_store[key].count(field) > 0) {
        value = kh_store[key][field];
        return true;
    }
    return false;
}

bool RedisDatabase::hexists(const string& key, const string& field) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kh_store.count(key) > 0 && kh_store[key].count(field) > 0) return true;
    return false;
}

bool RedisDatabase::hdel(const string& key, const vector<string>& fields, int& count) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kh_store.count(key) > 0) {
        for (const auto& field: fields) {
            if (kh_store[key].erase(field) > 0) count++;
        }
        return true;
    }
    return false;
}

bool RedisDatabase::hgetall(const string& key, unordered_map<string, string>& pairs) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kh_store.count(key) > 0) {
        pairs = kh_store[key];
        return true;
    }
    return false;
}

bool RedisDatabase::hkeys(const string& key, vector<string>& fields) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kh_store.count(key) > 0) {
        fields.clear();
        for (const auto& pair: kh_store[key]) {
            fields.push_back(pair.first);
        }
        return true;
    }
    return false;
}

bool RedisDatabase::hvals(const string& key, vector<string>& values) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kh_store.count(key) > 0) {
        values.clear();
        for (const auto& pair: kh_store[key]) {
            values.push_back(pair.second);
        }
        return true;
    }
    return false;
}

bool RedisDatabase::hlen(const string& key, int& length) {
    lock_guard<mutex> lock(db_mutex);
    purge();

    if (kh_store.count(key) > 0) {
        length = kh_store[key].size();
        return true;
    }
    return false;
}