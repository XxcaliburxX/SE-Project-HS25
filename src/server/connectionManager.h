#pragma once
#include <vector>
#include <sockpp/inet_address.h>
#include "server/connectionInfo.h"
#include <sockpp/tcp_acceptor.h>


class ConnectionManager {
public:

    ConnectionManager(sockpp::inet_address address);
    ~ConnectionManager();

private:
    sockpp::inet_address address;
    sockpp::tcp_acceptor acceptor;
    std::vector<ConnectionInfo> connections;
    void waitForEvent();
    void check_new_connections();
    void check_incoming_messages();
};