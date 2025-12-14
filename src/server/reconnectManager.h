#pragma once

#include <map>
#include <string>
#include <chrono>
#include <mutex>
#include <functional>

#include "common/message.h"
#include "server/playerServerInfo.h"

class ServerApp;
class MessageHandler;
class LobbyManager;
class Lobby;
class Game;

using rummikub::common::Message;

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
    using BroadcasterFn = std::function<void(const Message& msg, const std::vector<int>& broadcastList)>;

        /**
        * @brief Struct representing a pending player reconnection
        * @struct PendingPlayer
        */
        struct PendingPlayer {
            std::string lobbyId;
            int         playerId;
            bool        inGame;
            std::chrono::steady_clock::time_point windowExpiresAt;
        };

        /**
        * @brief Constructor for ReconnectManager.
        * @param timeoutMs The timeout duration for reconnections in milliseconds.
        * @param lM Reference to the lobby manager object
        * @param mH Reference to the message handler object
        * This constructor initializes the ReconnectManager with the provided object references
        * and timeout duration.
        */
        ReconnectManager(long timeoutMs, LobbyManager* lM, MessageHandler* mH)
            : reconnectTimeoutMs(timeoutMs), lobbyManager(lM),    messageHandler(mH) {}
        
        /// @brief Destructor
        ~ReconnectManager();

        // Operations

        /**
        * @brief Called when a player disconnects
        * @param playerId The ID of the disconnected player
        */
        void onPlayerDisconnected(int playerId);

        /// @brief Tick function to check for expired reconnect windows
        void tick();

        /**
        * @brief Checks if there is a pending reconnect for a given lobby
        * @param lobbyId The ID of the lobby to check
        * @return True if there is a pending reconnect for the lobby, false otherwise
        */
        bool hasPendingLobby(const std::string& lobbyId);


        /**
        * @brief Clears the pending reconnect for a player
        * @param playerId The ID of the player whose pending reconnect should be cleared
        */
        void clearPending(int playerId);

        /**
        * @brief Checks if a player can rejoin a lobby
        * @param playerId The ID of the player
        * @param lobbyId The ID of the lobby
        * @return True if the player can rejoin the lobby, false otherwise
        */
        bool canRejoinPlayer(int playerId, const std::string& lobbyId);

        /**
        * @brief Applies the logic upon a succesful reconnect
        * @param playerId The ID of the player
        * @param lobbyId The ID of the lobby
        * @return True if executed successfully
        */
        bool applyReconnect(int playerId, const std::string& lobbyId);

        /// @brief Sets the broadcaster function for sending messages to players.
        /// @param fn The broadcaster function to set.
        void setBroadcaster(BroadcasterFn fn);

    private:
        long reconnectTimeoutMs;
        LobbyManager*  lobbyManager;
        MessageHandler* messageHandler;

        std::mutex reconnectMutex;
        std::map<int, PendingPlayer> pending;

        /**
        * @brief Tick function to check for expired reconnect windows
        * @param e The PendingPlayer whose reconnection window has expired
        */
        void handleExpired(const PendingPlayer& e);

        /// @brief Function for broadcasting messages to players
        BroadcasterFn broadcaster;
};