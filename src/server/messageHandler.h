#pragma once

#include <queue>
#include <mutex>
#include <memory>
#include <functional>
#include <condition_variable>
#include <chrono>

#include "common/message.h"

class LobbyManager;

using rummikub::common::Message;

/* This class defines the message handler responsible for invoking other operations
 * based on the type of message received. Messages are received from the connection
 * manager and pushed into the queue. It goes through the queue and dispatches operations.
 */

class MessageHandler {
    public:
        MessageHandler();
        ~MessageHandler();

        // called by listening thread from network client
        void addMessage(const Message& msg);

        void sendServerMsgTo(int playerId, const std::string& text);

        // called by main loop to process queued messages
        void handleMessages();

        using BroadcasterFn = std::function<void(const Message& msg, const std::vector<int>& broadcastList)>;
        void setBroadcastFunction(BroadcasterFn fn);

        void setLobbyManager(LobbyManager* lm);

        void notifyDisconnect(int playerId);

    private:
        std::queue<Message> queue;
        std::mutex queueMutex;

        std::mutex disconnectMutex;
        std::queue<int> disconnectQueue;

        BroadcasterFn broadcaster;
        LobbyManager* lobbyManager = nullptr;

        void sendToClients(const Message& msg, const std::vector<int>& broadcastList);
};