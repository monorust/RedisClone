#ifndef REDIS_SERVER_H
#define REDIS_SERVER_H

#include <atomic>
using namespace std;

class RedisServer {
    private:
        int port;
        int serverSocket;
        atomic<bool> running;
        void setupSignalHandler();
    
    public:
        RedisServer(int port);
        void shutdown();
        void run();
};

#endif