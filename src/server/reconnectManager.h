#pragma once

//#include <SFML/Network.hpp>
#include <vector>
#include <map>
#include <string>
#include "common/message.h"
#include "sockpp/tcp_socket.h"
#include "server/connectionInfo.h"

class ReconnectManager {
    public:
        ReconnectManager(std::map<int, std::pair<long, std::string>> pendingReconnects, long reconnectTimeoutMs); // constructor
        ~ReconnectManager(); // destructor

        // Operations
        void registerDisconnect(int playerId, std::string lobbyId);
        void applyReconnect(ConnectionInfo& connectionInfo, int playerId, std::string lobbyId);
        void handleMissedReconnect();

    private:
        std::map<int, std::pair<long, std::string>> pendingReconnects; // key: playerId, value: pair of deadline and lobbyId
        long reconnectTimeoutMs; // timeout duration for reconnection
};