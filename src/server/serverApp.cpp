#include <iostream>
#include <sstream>
#include <csignal>
#include <atomic>
#include <thread>
#include <chrono>
#include "server/serverApp.h"

using rummikub::common::Message;

namespace {
    std::atomic<bool> terminate(false);
    extern "C" void handle_signal(int) {
        terminate.store(true);
    }
}

ServerApp::ServerApp(const std::string& address, uint16_t port, int reconnectTimeoutMs)
    : serverAddress(address), serverPort(port), reconnectTimeoutMs(reconnectTimeoutMs) {}

ServerApp::~ServerApp() {
    stop();
}

int ServerApp::start() {
    if (running) return 0;

    running = true;

    std::cout << "ServerApp: starting server on " << serverAddress << ":" << serverPort << " ..." << std::endl;

    // signal handlers for shutdown
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    messageHandler = std::make_unique<MessageHandler>();
    reconnectManager = std::make_unique<ReconnectManager>(std::map<int, std::pair<long, std::string>>(), 10000);
    lobbyManager = std::make_unique<LobbyManager>(1);

    try {
        sockpp::inet_address addr(serverAddress.c_str(), serverPort);

        connectionManager = std::make_unique<ConnectionManager>(addr, reconnectTimeoutMs, *messageHandler, *reconnectManager);
    } catch (const std::exception& e)
    {
        std::cerr << "ServerApp: failed to create ConnectionManagaer" << e.what() << std::endl;
        stop();
        return 1;
    }

    messageHandler->setLobbyManager(lobbyManager.get());

    // define broadcast function to be used for calling connection manager to send messages
    messageHandler->setBroadcastFunction([this](const rummikub::common::Message& msg, const std::vector<int>& broadcastList) {
        if (!connectionManager) {
            std::cerr << "ServerApp: connection manager does not exist" << std::endl;
            return;
        }

        for (const auto& playerId : broadcastList) {
            bool success = connectionManager->send_to_client(playerId, msg);

            if (!success) {
                std::cerr << "ServerApp: broadcaster failed to send message to player " << playerId << playerId << std::endl;
            }
        }
    });


    std::cout << "ServerApp: server started. Press Ctrl+C to stop." << std::endl;

    while (running && !terminate.load()) {
        if (messageHandler) messageHandler->handleMessages();

        std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }

    if (terminate.load()) {
        std::cout << "ServerApp: termination signal received, stopping server..." << std::endl;
    } else {
        std::cout << "ServerApp: stopping server..." << std::endl;
    }

    stop();
    return 0;
}

void ServerApp::stop() {
    if (!running) return;
    running = false;

    std::cout << "ServerApp: shutting down..." << std::endl;

    if (connectionManager) {
        connectionManager.reset();
    }

    if (reconnectManager) {
        reconnectManager.reset();
    }

    if (messageHandler) {
        messageHandler.reset();
    }

    if (lobbyManager) {
        lobbyManager.reset();
    }

    std::cout << "ServerApp: stopped." << std::endl;
}

ConnectionManager* ServerApp::getConnectionManager() const {
    return connectionManager ? connectionManager.get() : nullptr;
}

MessageHandler* ServerApp::getMessageHandler() const {
    return messageHandler ? messageHandler.get() : nullptr;
}

ReconnectManager* ServerApp::getReconnectManager() const {
    return reconnectManager ? reconnectManager.get() : nullptr;
}