#include <iostream>
#include "messageHandler.h"
#include "uiController.h"

MessageHandler::MessageHandler(UiController* uiC) : uiController(uiC) {}

void MessageHandler::addMessage(const Message& msg) {
    std::lock_guard<std::mutex> lock(queueMutex);
    queue.push(msg);
}

void MessageHandler::handleMessages() {
    std::queue<Message> localQ;

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        std::swap(localQ, queue);
    }

    while (!localQ.empty()) {
        Message msg = localQ.front();

        if (!uiController) {
            localQ.pop();
            continue;
        }

        // TODO: add all message handling here
        // Check emptiness, if okay move on to switch-case handling of messages

        localQ.pop();
    }
}