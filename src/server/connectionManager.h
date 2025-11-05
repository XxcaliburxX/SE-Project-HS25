#pragma once
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <vector>
#include <atomic>
#include <memory>
#include <sockpp/inet_address.h>
#include "common/message.h"
#include "server/connectionInfo.h"
#include <sockpp/tcp_acceptor.h>
#include <poll.h>
#include "server/messageHandler.h"
#include "server/reconnectManager.h"


class ConnectionManager {
public:

    ConnectionManager(sockpp::inet_address address, long reconnectTimeoutMs, MessageHandler& messageHandler, ReconnectManager& reconnectManager);
    ~ConnectionManager();
    bool send_to_client(int playerId, const Message& msg);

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
    std::shared_mutex connectionsMutex;//used to protect connections and fds vectors (reader-writer lock)

    MessageHandler& messageHandler;
    ReconnectManager& reconnectManager;

    long reconnectTimeoutMs;

    void waitForEvents();
    void handleEvents();
    void check_new_connections();
    bool check_incoming_messages(int i);
    void flush_outgoing(size_t i);
};