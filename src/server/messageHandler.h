#pragma once

#include <queue>
#include <mutex>
#include <memory>
#include <functional>
#include <condition_variable>
#include <chrono>
#include <unordered_set>

#include "common/message.h"

class ConnectionManager;
class LobbyManager;
class ReconnectManager;

using rummikub::common::Message;

 /**
 * @file messageHandler.h
 * @class MessageHandler
 * @brief Declaration of the MessageHandler class for handling server messages.
 * This class defines the message handler responsible for invoking other operations
 * based on the type of message received. Messages are received from the connection
 * manager and pushed into the queue. It goes through the queue and dispatches operations.
 */

class MessageHandler {
    public:
        /// @brief Constructor
        MessageHandler();

        /// @brief Destructor
        ~MessageHandler();

        /**
        * @brief Adds a message to the processing queue.
        * @param msg The message to add.
        * This function adds the message to a thread-safe queue for processing.
        */
        void addMessage(const Message& msg);

        /**
        * @brief Sends a message to specified clients.
        * @param msg The message to send.
        * @param broadcastList List of client IDs to send the message to.
        * This function uses the stored broadcaster function to send messages.
        */
        void sendServerMsgTo(int playerId, const std::string& text);

        /**
        * @brief Handles incoming messages and player disconnections.
        * This function processes all messages in the queue and handles player disconnections
        * by interacting with the LobbyManager as necessary.
        */
        void handleMessages();

        using BroadcasterFn = std::function<void(const Message& msg, const std::vector<int>& broadcastList)>;
        
        /**
        * @brief Sets the broadcaster function used to send messages to clients.
        * @param fn The broadcaster function to be used.
        * This function is stored and also passed to the LobbyManager if it exists.
        */
        void setBroadcastFunction(BroadcasterFn fn);

        /**
       * @brief Sets the ConnectionManager for the MessageHandler.
       * @param cm Pointer to the ConnectionManager instance.
       * This function stores the ConnectionManager
       */
        void setConnectionManager(ConnectionManager* cm) {connectionManager = cm;}

        /**
        * @brief Sets the LobbyManager for the MessageHandler.
        * @param lm Pointer to the LobbyManager instance.
        * This function stores the LobbyManager and also sets the broadcaster function
        * in the LobbyManager if both exist.
        */
        void setLobbyManager(LobbyManager* lm);

        /**
       * @brief Sets the ReconnectManager for the MessageHandler.
       * @param rm Pointer to the ReconnectManager instance.
       * This function stores the ReconnectManager and also sets the broadcaster function
       * in the ReconnectManager if both exist.
       */
        void setReconnectManager(ReconnectManager* rm);

        /**
        * @brief Notifies the MessageHandler of a player disconnection.
        * @param playerId The ID of the disconnected player.
        * This function adds the player ID to a thread-safe queue for processing.
        */
        void notifyDisconnect(int playerId);

    private:
        /// @brief Message queue and its mutex
        std::queue<Message> queue;

        /// @brief Mutex for the message queue
        std::mutex queueMutex;

        /// @brief Mutex for the disconnect queue
        std::mutex disconnectMutex;

        /// @brief Queue for disconnected player IDs
        std::queue<int> disconnectQueue;

        /// @brief Broadcaster function for sending messages
        BroadcasterFn broadcaster;

        /// @brief Pointer to the ConnectionManager instance
        ConnectionManager* connectionManager = nullptr;

        /// @brief Pointer to the LobbyManager instance 
        LobbyManager* lobbyManager = nullptr;

        /// @brief Pointer to the ReconnectManager instance
        ReconnectManager* reconnectManager = nullptr;

        /**
        * @brief Sends a message to specified clients.
        * @param msg The message to send.
        * @param broadcastList List of client IDs to send the message to.
        * This function uses the stored broadcaster function to send messages.
        */
        void sendToClients(const Message& msg, const std::vector<int>& broadcastList);
};