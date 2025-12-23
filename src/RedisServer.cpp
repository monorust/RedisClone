#include "../include/RedisCommand.h"
#include "../include/RedisDatabase.h"
#include "../include/RedisServer.h"

#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <thread>
#include <vector>
#include <string.h>
#include <signal.h>
using namespace std;

static RedisServer* globalServer = nullptr;

void signalHandler(int signum) {
    if (globalServer) {
        cout << endl << "Shutting down server..." << endl;
        globalServer->shutdown();
    }
    exit(signum);
}

void RedisServer::setupSignalHandler() {
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
}

RedisServer::RedisServer(int port) : port(port), serverSocket(-1), running(false) {
    globalServer = this;
    setupSignalHandler();
}

void RedisServer::shutdown() {
    running = false;

    if (!RedisDatabase::getInstance().dump("dump.rdb")) {
        cerr << "Error persisting data to dump.rdb" << endl;
    } else {
        cout << "Data persisted to dump.rdb" << endl;
    }

    if (serverSocket != -1) close(serverSocket);
    cout << "Server shutdown complete" << endl;
}

void RedisServer::run() {
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        cerr << "Error creating socket" << endl;
        return;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        cerr << "Error binding socket" << endl;
        return;
    }

    if (listen(serverSocket, 5) < 0) {
        cerr << "Error listening on socket" << endl;
        return;
    }

    cout << "Server listening on port " << port << endl;

    vector<thread> threads;
    RedisCommand commandHandler;

    running = true;
    while (running) {
        int clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket < 0) {
            if (running) {
                cerr << "Error accepting connection" << endl;
                continue;
            } else {
                break;
            }
        }

        threads.emplace_back([clientSocket, &commandHandler](){
            char buffer[1024];
            while (true) {
                memset(buffer, 0, sizeof(buffer));
                int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
                if (bytes <= 0) break;
                string request(buffer, bytes);
                string response = commandHandler.processCommand(request);
                send(clientSocket, response.c_str(), response.size(), 0);
            }
            close(clientSocket);
        });
    }

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }
}