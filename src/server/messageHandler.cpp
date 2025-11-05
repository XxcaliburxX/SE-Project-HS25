#include <iostream>
#include "messageHandler.h"
#include "common/message.h"

MessageHandler::MessageHandler(){}

void MessageHandler::addMessage(const Message& msg) {
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        queue.push(msg);
    }
    
    // TODO For demonstration we call handle message here.
    handleMessages();
}

void MessageHandler::handleMessages() {
    std::queue<Message> localQ;

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        std::swap(localQ, queue);
    }

    while (!localQ.empty()) {
        Message msg = localQ.front();

        //TODO add all message handling here
        if(msg.type == rummikub::common::MessageType::HEARTBEAT) {
            std::cout << "MessageHandler: received HEARTBEAT from " << msg.sender << std::endl;
            //TODO handle heartbeat
        } else if(msg.type == rummikub::common::MessageType::SERVERMESSAGE) {
            std::cout << "MessageHandler: received SERVERMESSAGE from " << msg.sender << ": " << msg.payload["text"] << std::endl;
        } else if(msg.type == rummikub::common::MessageType::JOINLOBBYREQUEST) {
            std::cout << "MessageHandler: received JOINLOBBYREQUEST from " << msg.sender << std::endl;
            //TODO handle join lobby request
        } else if(msg.type == rummikub::common::MessageType::HOSTLOBBYREQUEST) {
            std::cout << "MessageHandler: received HOSTLOBBYREQUEST from " << msg.sender << std::endl;
            //TODO handle host lobby request
        } else {
            std::cout << "MessageHandler: received unknown message type: " << msg.type << std::endl;
        }

        localQ.pop();
    }
}