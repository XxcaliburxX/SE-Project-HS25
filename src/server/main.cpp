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
int main(int argc, char** argv) {
    std::cout << "Hello, from Server!" << std::endl;

    std::string serverAddress = "127.0.0.1";
    uint16_t serverPort = 12345;
    int reconnectTimeoutMs = 10000;

    if (argc >= 2) serverAddress = argv[1];
    if (argc >= 3) serverPort = static_cast<uint16_t>(std::stoi(argv[2]));
    if (argc >= 4) reconnectTimeoutMs = std::stoi(argv[3]);

    //simple loop to send messages to clients by id for testing.
    /*while (true) {
        int id;
        std::string message;
        std::string line;
        std::cout << "sending to which client: ";
        if (!std::getline(std::cin, line)) break; // EOF or error
        std::istringstream iss(line);
        if (!(iss >> id)) continue; // parse client id

        std::cout << "sending what message: ";
        if (!std::getline(std::cin, message)) break; // full message line including spaces

        bool resul = cm.send_to_client(id, Message(rummikub::common::MessageType::SERVERMESSAGE, {{"text", message}}));
        if(!resul){
            std::cout << "Failed to send message to client... maybe client doesn't exist" << id << std::endl;
        }
    }*/

    ServerApp app(serverAddress, serverPort, reconnectTimeoutMs);
    return app.start();
}