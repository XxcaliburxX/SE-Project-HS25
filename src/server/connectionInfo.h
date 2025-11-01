#pragma once
#include <SFML/Network.hpp>
#include <socketpp/tcp_socket.h>
#include <string>

struct ConnectionInfo {
    int playerId;
    sockpp::tcp_socket clientSocket;
    std::string playerUsername;
    long lastHeartbeat;

    ConnectionInfo() = default;
    ConnectionInfo(int id, const sockpp::tcp_socket& socket, const std::string& username, long heartbeat)
        : playerId(id), clientSocket(socket), playerUsername(username), lastHeartbeat(heartbeat) {};
};

inline void to_json(nlohmann::json& j, const ConnectionInfo& ci) {
    j = nlohmann::json{
        {"playerId", ci.playerId},
        {"playerUsername", ci.playerUsername},
        {"lastHeartbeat", ci.lastHeartbeat}
    };
}