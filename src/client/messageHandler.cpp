#include <iostream>
#include "client/messageHandler.h"
#include "clientApp.h"
#include "uiController.h"
#include "common/message.h"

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
        // All Server --> Client messages
        // Check emptiness, if okay move on to switch-case handling of messages
        
        if(msg.payload.is_null()) {
            std::cout << "MessageHandler: received message with null payload from " << msg.sender << std::endl;
            localQ.pop();
            continue;
        }

        if(msg.type == rummikub::common::MessageType::HOSTLOBBYDETAILS) {
            std::cout << "MessageHandler: received HOSTLOBBYDETAILS from " << msg.sender << std::endl;
            // TODO handle host lobby details
        }
        else if(msg.type == rummikub::common::MessageType::LOBBIESDETAILS) {
            std::cout << "MessageHandler: received LOBBIESDETAILS from " << msg.sender << std::endl;
            // TODO handle lobbies details
        }
        else if(msg.type == rummikub::common::MessageType::JOINLOBBYDETAILS) {
            std::cout << "MessageHandler: received JOINLOBBYDETAILS from " << msg.sender << std::endl;
            // TODO handle join lobby details
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTREADYSTATUS) {
            std::cout << "MessageHandler: received BROADCASTREADYSTATUS from " << msg.sender << std::endl;
            // TODO handle broadcast ready status
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTREADYUP) {
            std::cout << "MessageHandler: received BROADCASTREADYUP from " << msg.sender << std::endl;
            // TODO handle broadcast ready up
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTSETTINGS) {
            std::cout << "MessageHandler: received BROADCASTSETTINGS from " << msg.sender << std::endl;
            // TODO handle broadcast settings
        }
        else if(msg.type == rummikub::common::MessageType::GOTKICKED) {
            std::cout << "MessageHandler: received GOTKICKED from " << msg.sender << std::endl;
            // TODO handle got kicked
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTLEADERBOARD) {
            std::cout << "MessageHandler: received BROADCASTLEADERBOARD from " << msg.sender << std::endl;
            // TODO handle broadcast leaderboard
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTPLAYERS) {
            std::cout << "MessageHandler: received BROADCASTPLAYERS from " << msg.sender << std::endl;
            // TODO handle broadcast players
        
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTGAMESTART) {
            std::cout << "MessageHandler: received BROADCASTGAMESTART from " << msg.sender << std::endl;
            // TODO handle broadcast game state
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTGAMESTATE) {
            std::cout << "MessageHandler: received BROADCASTGAMESTATE from " << msg.sender << std::endl;
            // TODO handle broadcast game state
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTPRIVATESTATE) {
            std::cout << "MessageHandler: received BROADCASTPRIVATESTATE from " << msg.sender << std::endl;
            // TODO handle broadcast private state
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTTABLESTATE) {
            std::cout << "MessageHandler: received BROADCASTTABLESTATE from " << msg.sender << std::endl;
            // TODO handle broadcast table state
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTVALIDATION) {
            std::cout << "MessageHandler: received BROADCASTVALIDATION from " << msg.sender << std::endl;
            // TODO handle broadcast validation
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTNEWTILE) {
            std::cout << "MessageHandler: received BROADCASTNEWTILE from " << msg.sender << std::endl;
            // TODO handle broadcast new tile
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTNEWTURN) {
            std::cout << "MessageHandler: received BROADCASTNEWTURN from " << msg.sender << std::endl;
            // TODO handle broadcast new turn
        }

        // Unknown message type
        else {
            std::cout << "MessageHandler: received unknown message type " << msg.type << " from " << msg.sender << std::endl;
        }
        localQ.pop();
    }
}