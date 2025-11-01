#pragma once

#include <SFML/Network.hpp>
#include <vector>
#include <map>
#include "common/message.h"
#include "sockpp/tcp_socket.h"
#include "connectionInfo.h"
#include "messageHandler.h"
#include "reconnectManager.h"
#include "message.h"

class ConnectionManager {
    public:
        ConnectionManager(sockpp::tcp_socket listenerSocket, std::map<int, ConnectionInfo> connections,
                            long heartbeatTimeoutMs, MessageHandler messageHandler, ReconnectManager reconnectManager,
                            int nextPlayerIdCounter); // constructor
        ~ConnectionManager(); // destructor

        // Operations
        void createConnection();
        void closeConnection(std::string playerId);
        MessageHandler messageListener();
        void broadcastToConnectionList(std::vector<std::string> playerIds, const rummikub::common::Message& msg);

    private:
        sockpp::tcp_socket listenerSocket;
        std::map<int, ConnectionInfo> connections; // key: playerId, value: ConnectionInfo
        long heartbeatTimeoutMs; // timeout duration for heartbeat
        MessageHandler messageHandler;
        ReconnectManager reconnectManager;
        int nextPlayerIdCounter; // counter for assigning new player IDs
};