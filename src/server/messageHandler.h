#pragma once

#include <SFML/Network.hpp>
#include <vector>
#include <map>
#include "common/message.h"
#include "sockpp/tcp_socket.h"
#include "connectionInfo.h"
#include "messageHandler.h"
#include "reconnectManager.h"
#include "message.h"

class ServerApp;

class MessageHandler {
    public:
        MessageHandler(ServerApp& serverApp, std::queue<rummikub::common::Message> messageQueue); // constructor
        ~MessageHandler(); // destructor

        // Operations
        void handleMessages(rummikub::common::Message msg);

    private:
        ServerApp& serverApp;
        std::queue<rummikub::common::Message> messageQueue;
};