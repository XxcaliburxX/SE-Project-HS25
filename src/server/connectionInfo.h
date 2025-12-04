#pragma once
#include <sockpp/tcp_socket.h>
#include <mutex>
#include <deque>

/**
* @struct ConnectionInfo
* @brief Manages player connection info
*
* This header file lists all the necessary structures for storing and managing
* the connnection information of players running an instance of the game.
*/

struct ConnectionInfo {
    int playerId;
    sockpp::tcp_socket clientSocket;
    std::string playerUsername;
    long lastHeartbeat;                         
    std::string messageBuffer;//this is needed, because if we read partial messages we need to store the rest for next time

    std::mutex outgoingMutex;//protects outgoingQueue
    std::deque<std::string> outgoingQueue;//queue of outgoing messages to be sent to client
    bool needsWrite = false;//indicates if there is data to write to client


    ///@brief Constructs a ConnectionInfo object
    ConnectionInfo() = default;

    ///@brief Move constructor
    ConnectionInfo(ConnectionInfo&& other) noexcept : playerId(other.playerId), needsWrite(other.needsWrite),
          clientSocket(std::move(other.clientSocket)),
          playerUsername(std::move(other.playerUsername)),
          lastHeartbeat(other.lastHeartbeat),
          messageBuffer(std::move(other.messageBuffer)) {
        std::lock_guard<std::mutex> lock(other.outgoingMutex);
        outgoingQueue = std::move(other.outgoingQueue);
    }

    ///@brief Move assignment operator
    ConnectionInfo& operator=(ConnectionInfo&& other) noexcept {
        if (this != &other) {
            std::lock_guard<std::mutex> lockThis(outgoingMutex);
            std::lock_guard<std::mutex> lockOther(other.outgoingMutex);

            playerId = other.playerId;
            clientSocket = std::move(other.clientSocket);
            playerUsername = std::move(other.playerUsername);
            lastHeartbeat = other.lastHeartbeat;
            messageBuffer = std::move(other.messageBuffer);
            outgoingQueue = std::move(other.outgoingQueue);
            needsWrite = other.needsWrite;
        }
        return *this;
    }

    ConnectionInfo(const ConnectionInfo&) = delete;
    ConnectionInfo& operator=(const ConnectionInfo&) = delete;
};