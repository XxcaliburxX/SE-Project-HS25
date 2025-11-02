#pragma once
#include <sockpp/tcp_socket.h>

struct ConnectionInfo {
    int playerId;
    sockpp::tcp_socket clientSocket;
    std::string playerUsername;
    long lastHeartbeat;
    std::string messageBuffer;
};