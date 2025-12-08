#include <iostream>
#include <thread>
#include <chrono>
#include <sys/socket.h>
#include <sys/time.h>
#include <cerrno>
#include "client/networkClient.h"
#include "clientApp.h"

using rummikub::common::Message;

NetworkClient::NetworkClient(ClientApp* app) : messageHandler(app) {
    heartbeatIntervalMs = 2000;
}

NetworkClient::~NetworkClient() {
    disconnectServer();
}

// connect to server and if successful start listener thread
bool NetworkClient::connectServer(const std::string& address, uint16_t port)
{
    std::lock_guard<std::mutex> lock(connectionMutex);

    if (connector.is_open()) return true;

    sockpp::inet_address addr(address.c_str(), port);

    constexpr  auto timeout = std::chrono::seconds(3);
    if (!connector.connect(addr, timeout)) {
        std::cerr << "NetworkClient: failed to connect to server. Error: " << connector.last_error_str() << std::endl;
        return false;
    }

    // timeout logic to avoid blocking read()
    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 500 * 1000; // 500 ms timeout

    int sockfd = connector.handle();

    if (sockfd >= 0) {
        if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv)) != 0) {
            std::cerr << "NetworkClient: setsockopt failed: " << strerror(errno) << std::endl;
        }
    }

    active = true;
    messageListenerThread = std::thread(&NetworkClient::messageListener, this);

    std::cout << "NetworkClient: successfully connected to server: " << address << ":" << port << std::endl;
    return true;
}

// disconnect from server and stop thread
void NetworkClient::disconnectServer() {
    active = false;

    {
        std::lock_guard<std::mutex> lock(connectionMutex);
        if (connector.is_open()) connector.close();
    }

    if (messageListenerThread.joinable()) messageListenerThread.join();

    std::cout << "NetworkClient: disconnected from server." << std::endl;
}

// serialize message and send to server
bool NetworkClient::sendMessage(const Message& msg) {
    nlohmann::json j = msg;
    std::string jsonString = j.dump();
    jsonString.push_back('\n');

    std::lock_guard<std::mutex> lock(connectionMutex);

    if (!connector.is_open()) return false;

    ssize_t bytesWritten = connector.write(jsonString.c_str(), jsonString.size());

    if (bytesWritten <= 0) {
        std::cerr << "NetworkClient: failed to send message. Error: " << connector.last_error_str() << std::endl;
        return false;
    }

    return true;
}

bool NetworkClient::sendHeartbeat() {
    Message msg("heartbeat", {});
    return sendMessage(msg);
}

bool NetworkClient::isConnected() const {
    std::lock_guard<std::mutex> lock(connectionMutex);
    return connector.is_open();
}

// listener thread for incoming messages, if messagreceived, forward to message handler
void NetworkClient::messageListener() {
    char buffer[2048];

    while (active) {
        ssize_t bytesReceived = 0;

        {
            std::lock_guard<std::mutex> lock(connectionMutex);
            if (!connector.is_open()) break;
        }

        bytesReceived = connector.read(buffer, sizeof(buffer));

        if (bytesReceived > 0) {
            readBuffer.append(buffer, buffer + bytesReceived);
            size_t pos;

            while ((pos = readBuffer.find('\n')) != std::string::npos) {
                std::string line = readBuffer.substr(0, pos);

                if (!line.empty()) {
                    try {
                        nlohmann::json j = nlohmann::json::parse(line);
                        Message msg = j.get<Message>();
                        messageHandler.addMessage(msg);
                    } catch (const std::exception& e) {
                        std::cerr << "NetworkClient: message parse error: " << e.what() << "with line: " << line << std::endl;
                    }
                }

                readBuffer.erase(0, pos + 1);
            }
        } else if (bytesReceived == 0) {
            std::cerr << "NetworkClient: connection got closed" << std::endl;

            Message m;
            m.type = rummikub::common::MessageType::SERVERDISCONNECTED;
            m.payload = nlohmann::json::object();
            m.payload["reason"] = "Connection to server lost";
            messageHandler.addMessage(m);

            break;
        } else {
            // issue reading, sleep thread and retry
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }

    // stop listening
    std::lock_guard<std::mutex> lock(connectionMutex);
    if (connector.is_open()) connector.close();
    active = false;
}

MessageHandler& NetworkClient::getMessageHandler() {
    return messageHandler;
}