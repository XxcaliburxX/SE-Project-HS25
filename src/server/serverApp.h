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


/**
* @file serverApp.h
* @class ServerApp
* @brief Declaration of the ServerApp class responsible for managing the server application.
* This class defines the server app which is the high-level server application object.
* It boots and manages all main server services.
*/

class ServerApp {
    public:
        /**
        * @brief Constructor for ServerApp.
        * @param address Server IP address to bind to.
        * @param port Server port to bind to.
        * @param reconnectTimeoutMs Timeout in milliseconds for client reconnections.
        */
        explicit ServerApp(const std::string& address = "127.0.0.1", uint16_t port = 12345,
            int reconnectTimeoutMs = 10000);
        
        /// @brief Destructor for ServerApp.
        ~ServerApp();

        /// @brief Starts the server application.
        int start();

        /// @brief Stops the server application.
        void stop();
        
        //Getter methods for main components
        /// @brief Gets the ConnectionManager instance.
        ConnectionManager* getConnectionManager() const;

        /// @brief Gets the MessageHandler instance.
        MessageHandler* getMessageHandler() const;

        /// @brief Gets the ReconnectManager instance.
        ReconnectManager* getReconnectManager() const;

    private:
        /// @brief Server IP address.
        std::string serverAddress;

        /// @brief Server port.
        uint16_t serverPort;

        /// @brief Timeout in milliseconds for client reconnections.
        int reconnectTimeoutMs;

        /// @brief Indicates if the server is running.
        bool running = false;
        
        /// @brief Unique pointer to the ConnectionManager instance.
        std::unique_ptr<ConnectionManager> connectionManager;

        /// @brief Unique pointer to the MessageHandler instance.
        std::unique_ptr<MessageHandler> messageHandler;

        /// @brief Unique pointer to the ReconnectManager instance.
        std::unique_ptr<ReconnectManager> reconnectManager;
        
        /// @brief Unique pointer to the LobbyManager instance.
        std::unique_ptr<LobbyManager> lobbyManager;
};