#pragma once

#include <queue>
#include <mutex>
#include "common/message.h"

/**
* @file messageHandler.h
* @brief Declaration of the MessageHandler class responsible for processing incoming messages.
* This class defines the message handler responsible for invoking other operations
* based on the type of message received. Messages are received from the network client
* and pushed into the queue. It goes through the queue dispatches operations via the
* ui controller.
*/


class ClientApp;

using rummikub::common::Message;

/**
* @class MessageHandler
* @brief Responsible for handling incoming messages from the server.
*/
class MessageHandler {
    public:
        /// @brief Constructor for MessageHandler.
        /// @param app Pointer to the ClientApp instance.
        explicit MessageHandler(ClientApp* app);

        // called by listening thread from network client
        /**
        * @brief Adds a message to the processing queue.
        * @param msg The message to be added.
        */
        void addMessage(const Message& msg);

        // called by ui controller main loop to process queued messages
        /// @brief Processes all messages in the queue.
        /// Handles all messages received from the server and updates the client state accordingly.
        void handleMessages();

    private:
        ClientApp* clientApp = nullptr;

        std::queue<Message> queue;
        std::mutex queueMutex;
};
