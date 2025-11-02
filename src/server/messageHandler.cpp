#include <iostream>
#include "messageHandler.h"

MessageHandler::MessageHandler(){}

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

        if(msg.type == rummikub::common::MessageType::HEARTBEAT) {
            std::cout << "MessageHandler: received HEARTBEAT from " << msg.sender << std::endl;
        } else {
            std::cout << "MessageHandler: received unknown message type: " << msg.type << std::endl;
        }

        localQ.pop();
    }
}