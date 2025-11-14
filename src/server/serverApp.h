#pragma once

#include <memory>
#include <string>
#include <map>
#include <utility>

#include <sockpp/inet_address.h>
#include "server/connectionManager.h"
#include "server/messageHandler.h"
#include "server/reconnectManager.h"
#include "server/lobbyManager.h"

/* This class defines the server app which is the high-level server application object.
 * It boots and manages all main server services.
 */

class ServerApp {
    public:
        explicit ServerApp(const std::string& address = "127.0.0.1", uint16_t port = 12345,
            int reconnectTimeoutMs = 10000);

        ~ServerApp();

        int start();

        void stop();

        ConnectionManager* getConnectionManager() const;
        MessageHandler* getMessageHandler() const;
        ReconnectManager* getReconnectManager() const;

    private:
        std::string serverAddress;
        uint16_t serverPort;
        int reconnectTimeoutMs;
        bool running = false;

        std::unique_ptr<ConnectionManager> connectionManager;
        std::unique_ptr<MessageHandler> messageHandler;
        std::unique_ptr<ReconnectManager> reconnectManager;
        std::unique_ptr<LobbyManager> lobbyManager;
};