#include "../include/RedisDatabase.h"
#include "../include/RedisServer.h"

#include <iostream>
#include <thread>
#include <chrono>
using namespace std;

int main(int argc, char* argv[]) {
    int port = 6379;
    if (argc >= 2) port = stoi(argv[1]);

    if (RedisDatabase::getInstance().load("dump.rdb")) {
        cout << "Loaded data from dump.rdb" << endl;
    } else {
        cout << "No existing data found" << endl;
    }

    cout << "Starting server on port " << port << endl;
    RedisServer server(port);

    thread persistanceThread([]() {
        while (true) {
            this_thread::sleep_for(chrono::seconds(300));
            if (!RedisDatabase::getInstance().dump("dump.rdb")) {
                cerr << "Error persisting data to dump.rdb" << endl;
            } else {
                cout << "Data persisted to dump.rdb" << endl;
            }
        }
    });
    persistanceThread.detach();

    server.run();

    return 0;
}