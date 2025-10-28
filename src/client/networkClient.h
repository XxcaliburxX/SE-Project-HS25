#pragma once

#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <nlohmann/json.hpp>
#include <sockpp/tcp_connector.h>
#include "messageHandler.h"
#include "common/message.h"

class UiController;

using rummikub::common::Message;

/* This class defines the network client responsible for maintaining the connection
 * between client and server as well as managing all sent and received messages with
 * heartbeat support. It runs a listener thread for incoming messages.
 */

class NetworkClient {
    public:
        explicit NetworkClient(UiController* uiController = nullptr);    // constructor
        ~NetworkClient();   // destructor

        // try to connect to server, return true on success
        bool connectServer(const std::string& address, uint16_t port);

        // disconnect from server and stop threads
        void disconnectServer();

        // serialize and send message to server
        bool sendMessage(const Message& msg);

        // send a heartbeat message
        bool sendHeartbeat();

        // check if the current connection is still active
        bool isConnected() const;

        MessageHandler& getMessageHandler();

    private:
        // listener loop for incoming messages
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