#pragma once

//#include <SFML/Network.hpp>
#include <vector>
#include <map>
#include <string>
#include "common/message.h"
#include "sockpp/tcp_socket.h"
#include "server/connectionInfo.h"

/**
* @file reconnectManager.h
* @class ReconnectManager
* @brief Declaration of the ReconnectManager class for handling player reconnections.
* This class manages player reconnections by tracking pending reconnects with deadlines
* and lobby associations. It provides methods to register disconnections, apply reconnections,
* and handle missed reconnections.
*/

class ReconnectManager {
    public:
        /**
        * @brief Constructor for ReconnectManager.
        * @param pendingReconnects A map of player IDs to their reconnect deadlines and lobby IDs.
        * @param reconnectTimeoutMs The timeout duration for reconnections in milliseconds.
        * This constructor initializes the ReconnectManager with the provided pending reconnects
        * and timeout duration.
        */
        ReconnectManager(std::map<int, std::pair<long, std::string>> pendingReconnects, long reconnectTimeoutMs);
        
        /// @brief Destructor
        ~ReconnectManager();

        // Operations
        /**
        * @brief Registers a player's disconnection for potential reconnection.
        * @param playerId The ID of the disconnected player.
        * @param lobbyId The ID of the lobby the player was in.
        * This function records the disconnection time and lobby association for the player.
        */
        void registerDisconnect(int playerId, std::string lobbyId);

        /** 
        * @brief Applies a player's reconnection.
        * @param connectionInfo The connection information for the reconnecting player.
        * @param playerId The ID of the player to reconnect.
        * @param lobbyId The ID of the lobby to reconnect the player to.
        * This function checks if the player has a pending reconnect and restores their connection
        * to the specified lobby if within the timeout period.
        */
        void applyReconnect(ConnectionInfo& connectionInfo, int playerId, std::string lobbyId);

        /// @brief Handles missed reconnections.
        void handleMissedReconnect();

    private:
        /// @brief Map of player IDs to their reconnect deadlines and lobby IDs.
        std::map<int, std::pair<long, std::string>> pendingReconnects;
        
        /// @brief Timeout duration for reconnections in milliseconds.
        long reconnectTimeoutMs;
};