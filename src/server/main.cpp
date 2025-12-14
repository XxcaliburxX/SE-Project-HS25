/**
 * @file main.cpp
 * @brief Entry point for the Rummikub server application.
 *
 * This program starts the server application, optionally using command-line
 * arguments to configure the server address, port, and reconnect timeout.
 *
 * Usage:
 *   ./server [address] [port] [reconnect_timeout_ms]
 *
 * Examples:
 *   ./server
 *   ./server 0.0.0.0 12345
 *   ./server 192.168.0.10 23456 15000
 */

#include <iostream>
#include "server/serverApp.h"
#include "common/message.h"
#include "server/messageHandler.h"
#include "server/connectionManager.h"
#include "server/reconnectManager.h"


/**
 * @brief Program entry point for the server application.
 *
 * Initializes server configuration based on command-line arguments
 * and starts the ServerApp.
 *
 * @param argc Number of command-line arguments.
 * @param argv Array of C-strings representing the arguments.
 *             - argv[1] (optional): server address (default: "127.0.0.1")
 *             - argv[2] (optional): server port (default: 12345)
 *             - argv[3] (optional): reconnect timeout in milliseconds (default: 10000)
 * @return Exit code of the application. Returns the result of ServerApp::start().
 */
#include <string>
#include <stdexcept>

int main(int argc, char** argv) {
    std::cout << "Hello, from Server!" << std::endl;

    std::string serverAddress = "127.0.0.1";
    uint16_t serverPort = 12345;
    int reconnectTimeoutMs = 10000;

    // New: support --bind/--port/--reconnect, while keeping positional args compatible.
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];

        if ((a == "--bind" || a == "--address") && i + 1 < argc) {
            serverAddress = argv[++i];
        } else if ((a == "--port" || a == "-p") && i + 1 < argc) {
            serverPort = static_cast<uint16_t>(std::stoi(argv[++i]));
        } else if ((a == "--reconnect" || a == "--reconnect-timeout-ms") && i + 1 < argc) {
            reconnectTimeoutMs = std::stoi(argv[++i]);
        } else if (a == "--help" || a == "-h") {
            std::cout
                << "Usage:\n"
                << "  ./server [address] [port] [reconnect_timeout_ms]\n"
                << "  ./server --bind <address> --port <port> [--reconnect <ms>]\n";
            return 0;
        } else if (!a.empty() && a[0] != '-') {
            // Positional fallback: address, port, reconnect
            // Consume remaining positional args in order
            serverAddress = a;
            if (i + 1 < argc) serverPort = static_cast<uint16_t>(std::stoi(argv[++i]));
            if (i + 1 < argc) reconnectTimeoutMs = std::stoi(argv[++i]));
            break;
        } else {
            throw std::runtime_error("Unknown option: " + a);
        }
    }

    // IMPORTANT for OCI: use 0.0.0.0 to listen publicly via the VM's NIC.
    ServerApp app(serverAddress, serverPort, reconnectTimeoutMs);
    return app.start();
}
