# RedisClone

A lightweight, Redis-compatible in-memory data store implemented in C++. Fully compatible with the official `redis-cli`, supporting strings, lists, and hashes, with multi-client concurrency, persistence, and RESP protocol support.

## Project Overview

### Key Features

- Runs on **default port 6379**  
- Uses the **Redis Serialization Protocol (RESP)** over TCP sockets  
- Provides **automatic persistence** with periodic and shutdown dumps to `dump.rdb` (auto-loads on startup)  
- Supports **multi-client connections**, each handled in its own `std::thread`  
- Ensures **thread-safe operations** via `std::mutex` around in-memory data stores  
- Implements a **singleton database** for a shared state across clients  
- Stores **strings, lists, and hashes** in dedicated internal maps (`kv_store`, `kl_store`, `kh_store`)  
- Supports **key expiration** with lazy eviction of expired keys  
- Fully compatible with the **RESP protocol**, handling both inline and array command formats   

### Supported Commands

- **Common Commands:** PING, ECHO, FLUSHALL, KEYS, TYPE, DEL, EXPIRE, RENAME  
- **Key/Value Commands:** SET, GET  
- **List Commands:** LGET, LLEN, LPUSH/RPUSH (multi-element), LPOP/RPOP, LREM, LSET, LINDEX  
- **Hash Commands:** HSET, HGET, HEXISTS, HDEL, HGETALL, HKEYS, HVALS, HLEN  


## Build Instructions

Requires a C++17-compatible compiler.

**Build using Makefile**

```bash
make          # compile server
make rebuild  # clean and rebuild
make clean    # remove build artifacts
```

## Usage Instructions

**Start the server**

```bash
./redis-server           # default port 6379
./redis-server 6380      # specify a custom port
```

**Connect with redis-cli**

```bash
redis-cli -p 6379
> PING
PONG
> SET key "value"
OK
> GET key
"value"
```

# Redis Server Command Reference

This document lists all commands supported by `redis-server` and their usage.

## Common Commands

| Command   | Usage                | Description                     |
|-----------|----------------------|---------------------------------|
| PING      | `PING`               | Check server connectivity       |
| ECHO      | `ECHO <msg>`         | Echo back the provided message  |
| FLUSHALL  | `FLUSHALL`           | Delete all keys in the database |
| KEYS      | `KEYS *`             | List all keys                   |
| TYPE      | `TYPE <key>`         | Return the type of a key        |
| DEL       | `DEL <key>`          | Delete a key                    |
| EXPIRE    | `EXPIRE <key> <s>`   | Set a TTL (seconds) on a key    |
| RENAME    | `RENAME <old> <new>` | Rename a key                    |

## Key/Value Commands

| Command | Usage               | Description              |
|---------|---------------------|--------------------------|
| SET     | `SET <key> <value>` | Store a string value     |
| GET     | `GET <key>`         | Retrieve a string value  |

## List Commands

| Command | Usage                                     | Description                             |
|---------|-------------------------------------------|-----------------------------------------|
| LGET    | `LGET <key>`                              | Return all elements of a list           |
| LLEN    | `LLEN <key>`                              | Get the length of a list                |
| LPUSH   | `LPUSH <key> <v1> [v2 ...]`               | Push elements to the head of a list     |
| RPUSH   | `RPUSH <key> <v1> [v2 ...]`               | Push elements to the tail of a list     |
| LPOP    | `LPOP <key>`                              | Pop element from the head               |
| RPOP    | `RPOP <key>`                              | Pop element from the tail               |
| LREM    | `LREM <key> <count> <value>`              | Remove occurrences of a value           |
| LSET    | `LSET <key> <index> <value>`              | Set value at a specific index           |
| LINDEX  | `LINDEX <key> <index>`                    | Get value at a specific index           |

## Hash Commands

| Command | Usage                                        | Description                               |
|---------|----------------------------------------------|-------------------------------------------|
| HSET    | `HSET <key> <field> <value> [f2 v2 ...]`     | Set one or more fields in a hash          |
| HGET    | `HGET <key> <field>`                         | Retrieve value for a field                |
| HEXISTS | `HEXISTS <key> <field>`                      | Check if a field exists                   |
| HDEL    | `HDEL <key> <field> [f2 ...]`                | Delete one or more fields                 |
| HGETALL | `HGETALL <key>`                              | Get all fields and values                 |
| HKEYS   | `HKEYS <key>`                                | Get all fields                            |
| HVALS   | `HVALS <key>`                                | Get all values                            |
| HLEN    | `HLEN <key>`                                 | Get the number of fields                  |
