#pragma once

#include <string>
#include <map>
#include <functional>
#include <memory>
#include <mutex>

#include "common/message.h"
#include "server/playerServerInfo.h"

/**
* @file lobbyManager.h
* @class LobbyManager
* @brief Declaration of the LobbyManager class for managing multiple game lobbies
* This header file contains the declaration of the LobbyManager class, which is responsible
* for managing multiple game lobbies, including creation, deletion, and player management.
*/

class Lobby;
class ServerApp;

using rummikub::common::Message;

class LobbyManager {
public:
    using BroadcasterFn = std::function<void(const rummikub::common::Message& msg, const std::vector<int>& broadcastList)>;
    /**
    * @brief Constructs a LobbyManager object
    * @param nextLobbyIdCounter The initial counter for generating unique lobby IDs
    * This constructor initializes the LobbyManager with the provided lobby ID counter.
    */
    LobbyManager(int nextLobbyIdCounter, ServerApp* serverApp);

    /// @brief Destructor for the LobbyManager class
    ~LobbyManager();

    /// @brief Sets the broadcaster function for sending messages to players.
    /// @param fn The broadcaster function to set.
    void setBroadcaster(BroadcasterFn fn);

    /**
    * @brief Creates a new lobby.
    * @param hostPlayerId The ID of the host player.
    * @param hostPlayerName The name of the host player.
    * @param lobbyName The name of the lobby.
    * @param lobbyPassword The password for the lobby.
    * @return The unique ID of the newly created lobby.
    */
    std::string createLobby(int hostPlayerId, const std::string& hostPlayerName,
        const std::string& lobbyName, const std::string& lobbyPassword, const std::string& avatar);
    
    /// @brief Closes an existing lobby.
    /// @param lobbyId The unique ID of the lobby to close.
    void closeLobby(const std::string& lobbyId);
    
    /// @brief Retrieves a lobby by its ID.
    /// @param lobbyId The unique ID of the lobby to retrieve.
    /// @return A pointer to the Lobby instance, or nullptr if not found.
    Lobby* getLobby(const std::string& lobbyId);

    /// @brief Broadcasts the list of lobbies to the specified players.
    /// @param broadcastList The list of player IDs to broadcast the lobby list to.
    void broadcastLobbyList(const std::vector<int>& broadcastList);

    /// @brief Handles the disconnection of a player.
    /// @param playerId The ID of the disconnected player.
    void handlePlayerDisconnect(int playerId);

    int getActiveLobbies() const {return static_cast<int>(lobbies.size());}

    Lobby* getLobbyOfPlayer(int playerId);

    void checkAIPlayers();

    /// @brief Pointer to the ServerApp instance
    ServerApp* serverApp;

    /// @brief Periodic tick function for lobby management tasks
    void tick();
    
private:
    /// @brief Map of lobby IDs to Lobby instances
    std::map<std::string, std::unique_ptr<Lobby>> lobbies;

    /// @brief Counter for generating unique lobby IDs
    int nextLobbyIdCounter;

    /// @brief Mutex for synchronizing access to lobby data
    mutable std::mutex mutex;

    /// @brief Function for broadcasting messages to players
    BroadcasterFn broadcaster;
    
    /// @brief Generates a unique lobby ID.
    /// @return A unique lobby ID as a string.
    std::string createLobbyId();
};