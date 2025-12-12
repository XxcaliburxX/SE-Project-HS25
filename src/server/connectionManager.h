#pragma once
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <vector>
#include <atomic>
#include <memory>
#include <sockpp/inet_address.h>
#include "common/message.h"
#include "server/connectionInfo.h"
#include <sockpp/tcp_acceptor.h>
#include <poll.h>
#include "server/messageHandler.h"
#include "server/reconnectManager.h"

/**
* @class ConnectionManager
* @brief Manages player connections
*
* This header file defines the ConnectionManager class, which is responsible for
* accepting new player connections, handling incoming and outgoing messages,
* and managing the lifecycle of player connections.
*/
class ConnectionManager {
public:
    /**
    * @brief Constructs a ConnectionManager object
    * @param address The address to bind the acceptor to
    * @param reconnectTimeoutMs The timeout for reconnections
    * @param messageHandler Reference to the MessageHandler
    * @param reconnectManager Reference to the ReconnectManager
    */
    ConnectionManager(sockpp::inet_address address, long reconnectTimeoutMs, MessageHandler& messageHandler, ReconnectManager& reconnectManager);
    
    /// @brief Destructs the ConnectionManager object
    ~ConnectionManager();

    /**
    * @brief Sends a message to a client identified by playerId.
    * @param playerId The ID of the player to send the message to.
    * @param msg The message to send.
    * @return true if the message was queued successfully, false if the playerId was not
    */
    bool send_to_client(int playerId, const Message& msg);

    /**
    * @brief Gets a new unique player ID.
    * @return A unique player ID as an integer.
    */
    int get_new_playerid();

    bool reassignPlayerId(int oldId, int newId);

private:
    ///@brief Next player ID to assign
    int nextPlayerId = 1;
    
    ///@brief Mutex to protect nextPlayerId
    std::mutex playerIdMutex;

    ///@brief Address to bind the acceptor to
    sockpp::inet_address address;

    ///@brief Acceptor for incoming connections
    sockpp::tcp_acceptor acceptor;

    ///@brief List of active connections
    std::vector<ConnectionInfo> connections;

    ///@brief Poll file descriptors
    std::vector<pollfd> fds;
    
    //thread stuff
    /// @brief Pipe file descriptors for waking up the poll thread
    int pipefd[2];

    /// @brief Worker thread for handling connections
    std::thread worker;

    /// @brief Flag to stop the worker thread
    std::atomic<bool> stopThread{false};

    /// @brief Mutex to protect connections and fds vectors (reader-writer lock)
    std::shared_mutex connectionsMutex;

    ///@brief Reference to the MessageHandler
    MessageHandler& messageHandler;
    ///@brief Reference to the ReconnectManager
    ReconnectManager& reconnectManager;

    ///@brief Timeout for reconnections
    long reconnectTimeoutMs;

    /**
    * @brief Waits for events on all connections using poll.
    */
    void waitForEvents();
    /// @brief Handles events that occurred on the connections.
    void handleEvents();

    /// @brief Checks for new connections and adds them to the list
    void check_new_connections();

    /**  
    * @brief Checks for incoming messages from a client.
    * @param i The index of the client in the connections list.
    * @return true if the client is still connected, false if disconnected.
    */

    /**
    * @brief Checks for incoming messages from a client.
    * @param i The index of the client in the connections list.
    * @return true if the client is still connected, false if disconnected.
    */
    bool check_incoming_messages(int i);

    /** 
    * @brief Flushes outgoing messages to a client.
    * @param i The index of the client in the connections list.
    */
    void flush_outgoing(size_t i);
};