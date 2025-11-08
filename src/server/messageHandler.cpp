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
    //test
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
        
        //Check message payload
        if(msg.payload.is_null()) {
            std::cout << "MessageHandler: received message with null payload from " << msg.sender << std::endl;
            localQ.pop();
            continue;
        }

        //TODO add all message handling here (Client --> Server)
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
        } else if(msg.type == rummikub::common::MessageType::GETLOBBIESREQUEST) {
            std::cout << "MessageHandler: received GETLOBBIESREQUEST from " << msg.sender << std::endl;
            //TODO handle get lobbies request
        } else if(msg.type == rummikub::common::MessageType::READYSTATUS) {
            std::cout << "MessageHandler: received READYSTATUS from " << msg.sender << std::endl;
            //TODO handle ready status
        } else if(msg.type == rummikub::common::MessageType::NOTIFYREADYUP) {
            std::cout << "MessageHandler: received NOTIFYREADYUP from " << msg.sender << std::endl;
            //TODO handle notify ready up
        } else if(msg.type == rummikub::common::MessageType::UPDATESETTINGS) {
            std::cout << "MessageHandler: received SERVERMESSAGE from " << msg.sender << std::endl;
            //TODO handle update settings
        } else if(msg.type == rummikub::common::MessageType::REMOVEPLAYER) {
            std::cout << "MessageHandler: received REMOVEPLAYER from " << msg.sender << std::endl;
            //TODO handle remove player
        } else if(msg.type == rummikub::common::MessageType::SENDLEAVELOBBY) {
            std::cout << "MessageHandler: received SENDLEAVELOBBY from " << msg.sender << std::endl;
            //TODO handle send leave lobby
        } else if(msg.type == rummikub::common::MessageType::GETLEADERBOARD) {
            std::cout << "MessageHandler: received GETLEADERBOARD from " << msg.sender << std::endl;
            //TODO handle get leaderboard
        } else if(msg.type == rummikub::common::MessageType::GETPLAYERSREQUEST) {
            std::cout << "MessageHandler: received GETPLAYERSREQUEST from " << msg.sender << std::endl;
            //TODO handle get players request
        } else if(msg.type == rummikub::common::MessageType::GAMESTART) {
            std::cout << "MessageHandler: received GAMESTART from " << msg.sender << std::endl;
            //TODO handle start game request
        } else if(msg.type == rummikub::common::MessageType::GETGAMESTATE) {
            std::cout << "MessageHandler: received GETGAMESTATE from " << msg.sender << std::endl;
            //TODO handle get game state request
        } else if(msg.type == rummikub::common::MessageType::SENDTABLESTATE) {
            std::cout << "MessageHandler: received SENDTABLESTATE from " << msg.sender << std::endl;
            //TODO handle send table state
        } else if(msg.type == rummikub::common::MessageType::ENDTURN) {
            std::cout << "MessageHandler: received ENDTURN from " << msg.sender << std::endl;
            //TODO handle end turn
        } else if(msg.type == rummikub::common::MessageType::SENDTIMERENDED) {
            std::cout << "MessageHandler: received SENDTIMERENDED from " << msg.sender << std::endl;
            //TODO handle send timer ended
        } else if(msg.type == rummikub::common::MessageType::SENDTABLERESET) {
            std::cout << "MessageHandler: received SENDTABLERESET from " << msg.sender << std::endl;
            //TODO handle send table reset
        } else if(msg.type == rummikub::common::MessageType::SENDCHATMESSAGE) {
            std::cout << "MessageHandler: received SENDCHATMESSAGE from " << msg.sender << std::endl;
            //TODO handle send chat message
        } else if(msg.type == rummikub::common::MessageType::SENDREACTION) {
            std::cout << "MessageHandler: received SENDREACTION from " << msg.sender << std::endl;
            //TODO handle send reaction
        } else if(msg.type == rummikub::common::MessageType::REJOINLOBBYREQUEST) {
            std::cout << "MessageHandler: received REJOINLOBBYREQUEST from " << msg.sender << std::endl;
            //TODO handle rejoin lobby request
        }
        //TODO handle other message types        
        else {
            std::cout << "MessageHandler: received unknown message type: " << msg.type << std::endl;
        }

        localQ.pop();
    }
}