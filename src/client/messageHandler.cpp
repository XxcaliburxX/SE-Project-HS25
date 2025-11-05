#include <iostream>
#include "client/messageHandler.h"
#include "clientApp.h"
#include "uiController.h"

MessageHandler::MessageHandler(ClientApp* app) : clientApp(app) {}

void MessageHandler::addMessage(const Message& msg) {
    std::lock_guard<std::mutex> lock(queueMutex);
    queue.push(msg);
}

// called in the main loop of ui controller
void MessageHandler::handleMessages() {
    std::queue<Message> localQ;

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        std::swap(localQ, queue);
    }

    while (!localQ.empty()) {
        Message msg = localQ.front();

        if (!clientApp) {
            localQ.pop();
            continue;
        }

        // TODO: add all message handling here
        // Check emptiness, if okay move on to switch-case handling of messages

        localQ.pop();
    }
}