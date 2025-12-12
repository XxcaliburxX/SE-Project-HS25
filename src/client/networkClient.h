#pragma once

#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <nlohmann/json.hpp>
#include <sockpp/tcp_connector.h>
#include "messageHandler.h"
#include "common/message.h"

/**
* @file networkClient.h
* @brief Header file for the NetworkClient class
* This class defines the network client responsible for maintaining the connection
* between client and server as well as managing all sent and received messages with
* heartbeat support. It runs a listener thread for incoming messages.
*/

class UiController;

using rummikub::common::Message;

/**
* @class NetworkClient
* @brief Represents the network client responsible for communication with the server.
*/
class NetworkClient {
    public:
        /**
        * @brief Constructor for NetworkClient.
        * @param app Pointer to the ClientApp instance.
        */
        explicit NetworkClient(ClientApp* app = nullptr);    // constructor

        /// @brief Destructor for NetworkClient.
        ~NetworkClient();   // destructor

        // try to connect to server, return true on success
        /**
        * @brief Connects to the server at the specified address and port.
        * @param address The server address.
        * @param port The server port.
        * @return True if the connection was successful, false otherwise.
        */
        bool connectServer(const std::string& address, uint16_t port);

        // disconnect from server and stop threads
        /// @brief Disconnects from the server and stops the listener thread.
        void disconnectServer();

        // serialize and send message to server
        /**
        * @brief Sends a message to the server.
        * @param msg The message to be sent.
        * @return True if the message was sent successfully, false otherwise.
        */
        bool sendMessage(const Message& msg);

        // send a heartbeat message
        /**
        * @brief Sends a heartbeat message to the server to maintain the connection.
        * @return True if the heartbeat message was sent successfully, false otherwise.
        */
        bool sendHeartbeat();

        // check if the current connection is still active
        /**
        * @brief Checks if the client is currently connected to the server.
        * @return True if connected, false otherwise.
        */
        bool isConnected() const;

        /**
        * @brief Gets the MessageHandler instance.
        * @return Reference to the MessageHandler.
        */
        MessageHandler& getMessageHandler();

    private:
        // listener loop for incoming messages
        /// @brief Listener thread for incoming messages. Runs until disconnectServer is called.
        void messageListener();

        //std::string serverAddress;
        //uint16_t serverPort;
        sockpp::tcp_connector connector;
        uint64_t heartbeatIntervalMs = 0;
        std::atomic<bool> active;
        MessageHandler messageHandler;

        mutable std::mutex connectionMutex; // lock for listener and main thread
        std::thread messageListenerThread;
        std::string readBuffer;
};