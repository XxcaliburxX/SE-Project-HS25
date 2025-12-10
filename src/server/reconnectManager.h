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

        void onPlayerDisconnected(int playerId);

        bool onRejoinRequest(int connId, int rejoinPlayerId, const std::string& lobbyId);

        void tick();

        bool hasPendingLobby(const std::string& lobbyId);

        void clearPending(int playerId);

        /// @brief Sets the broadcaster function for sending messages to players.
        /// @param fn The broadcaster function to set.
        void setBroadcaster(BroadcasterFn fn);

    private:
        long reconnectTimeoutMs;
        LobbyManager*  lobbyManager;
        MessageHandler* messageHandler;

        std::mutex reconnectMutex;
        std::map<int, PendingPlayer> pending;

        void handleExpired(const PendingPlayer& e);

        /// @brief Function for broadcasting messages to players
        BroadcasterFn broadcaster;
};