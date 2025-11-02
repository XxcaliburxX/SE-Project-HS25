#pragma once
#include <thread>
#include <vector>
#include <sockpp/inet_address.h>
#include "server/connectionInfo.h"
#include <sockpp/tcp_acceptor.h>
#include <poll.h>
#include <server/messageHandler.h>

class ConnectionManager {
public:

    ConnectionManager(sockpp::inet_address address, MessageHandler& messageHandler);
    ~ConnectionManager();

private:
    int nextPlayerId = 1;
    sockpp::inet_address address;
    sockpp::tcp_acceptor acceptor;
    std::vector<ConnectionInfo> connections;
    std::vector<pollfd> fds;
    
    //thread stuff
    int pipefd[2];
    std::thread worker;
    std::atomic<bool> stopThread{false};

    MessageHandler& messageHandler;

    void waitForEvents();
    void handleEvents();
    void check_new_connections();
    bool check_incoming_messages(int i);
};