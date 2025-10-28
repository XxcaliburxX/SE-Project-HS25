#pragma once

#include <queue>
#include <mutex>
#include "common/message.h"

class UiController;

using rummikub::common::Message;

/* This class defines the message handler responsible for invoking other operations
 * based on the type of message received. Messages are received from the network client
 * and pushed into the queue. It goes through the queue dispatches operations via the
 * ui controller.
 */

class MessageHandler {
    public:
        MessageHandler(UiController* uiC);

        // called by listening thread from network client
        void addMessage(const Message& msg);

        // called by ui controller main loop to process queued messages
        void handleMessages();

    private:
        UiController* uiController;
        std::queue<Message> queue;
        std::mutex queueMutex;
};