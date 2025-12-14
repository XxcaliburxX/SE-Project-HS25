#pragma once

#include <string>
#include <vector>
#include <map>
#include <tuple>
#include <mutex>
#include <functional>
#include <memory>

#include "server/playerServerInfo.h"
#include "common/message.h"

#include "server/game.h"
#include "server/aiManager.h"

// Attributes: settings, chatMessages, leaderboardEEntries (roundscore) might be wrong
// (samuel) adjusted lobby header (not final), need to add description

/**
* @file lobby.h
* @class Lobby
* @brief Declaration of the Lobby class for managing game lobbies
* This header file contains the declaration of the Lobby class, which is responsible
* for managing game lobbies, including player management, game state, and communication.
*/

class Lobby {
public:
    using BroadcasterFn = std::function<void(const rummikub::common::Message& msg, const std::vector<int>& broadcastList)>;
    /// @brief Enumeration representing the state of the lobby.
    enum class State {
        WAITING,
        RUNNING,
        FINISHED
    };

    /// @brief Structure representing a leaderboard entry for a player.
    struct leaderboardEntry {
        int playerId;
        std::string playerName;
        std::vector<int> roundScores;
        int totalScore;
    };

    /**
    * @brief Constructs a Lobby object
    * @param id The unique identifier for the lobby
    * @param name The name of the lobby
    * @param password The password for the lobby (if any)
    * @param hostId The ID of the host player
    * This constructor initializes the lobby with the provided parameters.
    */
    Lobby(std::string  id, std::string  name, std::string  password,
            int hostId);

    /// @brief Destructor for the Lobby class
    ~Lobby();

    /// @brief Adds the host player to the lobby.
    /// @param hostInfo The PlayerServerInfo of the host player.
    void addHostPlayer(const PlayerServerInfo& hostInfo);

    /**
    * @brief Adds a player to the lobby.
    * @param playerInfo The PlayerServerInfo of the player to add.
    * @param password The password provided by the player.
    * @param errorTxt A string to hold any error messages.
    * @return True if the player was added successfully, false otherwise.
    */
    bool addPlayer(const PlayerServerInfo& playerInfo, const std::string& password, std::string& errorTxt);
    
    /**
    * @brief Removes a player from the lobby.
    * @param playerId The ID of the player to remove.
    * @return True if the lobby is empty after removal, false otherwise
    */
    bool removePlayer(int playerId);

    /**
    * @brief Kicks a player from the lobby.
    * @param senderId The ID of the player sending the kick request.
    * @param targetPlayerId The ID of the player to be kicked.
    * @param reason The reason for kicking the player.
    * @param errorTxt A string to hold any error messages.
    * @return True if the player was kicked successfully, false otherwise
    */
    bool kickPlayer(int senderId, int targetPlayerId, const std::string& reason, std::string& errorTxt);

    /**
    * @brief Sets a player's ready status.
    * @param playerId The ID of the player.
    * @param ready The ready status to set.
    */
    void setReady(int playerId, bool ready);

    /**
    * @brief Handles a player's ready-up request.
    * @param senderId The ID of the player sending the ready-up request.
    */
    void onReadyUp(int senderId);

    /**
    * @brief Handles a player's request to view the leaderboard.
    * @param playerId The ID of the player requesting the leaderboard.
    */
    void onLeaderBoard(int playerId);

    /// @brief Broadcasts the list of players and their ready status to all players in the lobby.
    void broadcastPlayers();

    /// @brief Starts the game.
    /// @param senderId The ID of the player sending the start game request.
    void startGame(int senderId);

    /// @brief Updates the game state for all players or a specific player.
    /// @param playerId The ID of the player to send the update to (-1 for all players).
    void updateGameState(int playerId);

    /// @brief Sends the private game state to a specific player.
    /// @param playerId The ID of the player to send the private state to.
    void sendPrivateState(int playerId);

    /// @brief Retrieves the current game settings.
    /// @return A tuple containing the number of rounds, timer duration, and extreme mode status
    std::tuple<int, int, bool> getSettings() const {std::lock_guard<std::mutex> lock(lobbyMutex); return settings;};
    
    /**
    * @brief Updates the game settings.
    * @param senderId The ID of the player sending the update.
    * @param newSettings A tuple containing the new settings (rounds, timer, extreme
    * This method updates the lobby's game settings if the sender is the host.
    */
    void updateSettings(int senderId, std::tuple<int, int, bool> newSettings);

    /// @brief Broadcasts the current game settings to all players in the lobby.
    void broadcastSettings();
    
    // Getters, Setters and other methods

    /// @brief Gets the lobby ID.
    /// @return The lobby ID as a string.
    std::string getId() const {return lobbyId;};

    /// @brief Gets the lobby name.
    /// @return The lobby name as a string.
    std::string getName() const {return lobbyName;}

    /// @brief Gets the lobby password.
    /// @return The lobby password as a string.
    std::string getPassword() const {return lobbyPassword;}

    /// @brief Gets the current state of the lobby.
    /// @return The current State of the lobby.
    State getState() const {std::lock_guard<std::mutex> lock(lobbyMutex); return lobbyState;};

    /// @brief Gets the host player ID.
    /// @return The host player ID as an integer.
    int getHostId() const {std::lock_guard<std::mutex> lock(lobbyMutex); return hostId;}

    /// @brief Gets the list of players in the lobby.
    /// @return A map of player IDs to PlayerServerInfo objects.
    std::map<int, PlayerServerInfo> getPlayers() const {std::lock_guard<std::mutex> lock(lobbyMutex); return players;}
    
    /// @brief Gets the list of player IDs in the lobby, excluding a specific player.
    /// @param excludedId The ID of the player to exclude.
    /// @return A vector of player IDs excluding the specified player.
    std::vector<int> getPlayerIdsExcept(int excludedId) const;
    
    /// @brief Sets the broadcaster function for sending messages to players.
    /// @param fn The broadcaster function to set.
    void setBroadcaster(BroadcasterFn fn);
    
    /// @brief Broadcasts a server message to all players in the lobby.
    /// @param text The message text to broadcast.
    /// @param playerId -1 if sending to all players, else provide player ID
    void broadcastServerMessage(const std::string& text, int playerId) const;

    /// @brief Broadcasts a chat message from a player to all other players in the lobby.
    /// @param senderId The ID of the player sending the chat message.
    /// @param text The chat message text to broadcast.
    void broadcastChatMessage(int senderId, const std::string& text) const;
    
    /// @brief Retrieves the current round number.
    /// @return The current round number as an integer.
    int getRoundNumber() const {std::lock_guard<std::mutex> lock(lobbyMutex); return roundNumber;}
    
    /// @brief Applies the results of a round to the lobby's leaderboard.
    /// @param winnerId The ID of the player who won the round.
    /// @param roundPlayers The list of players who participated in the round.
    void applyRoundResult(int winnerId, const std::vector<PlayerServerInfo>& roundPlayers);
    
    /// @brief Sets the lobby's state.
    /// @param newState The new State to set for the lobby.
    void setState(State newState) {std::lock_guard<std::mutex> lock(lobbyMutex); lobbyState = newState;}

    /// @brief Checks if a match is currently active in the lobby.
    /// @return True if a match is active, false otherwise.
    bool isMatchActive() const {std::lock_guard<std::mutex> lock(lobbyMutex); return matchActive;}
    
    /// @brief Retrieves the current Game instance for the lobby.
    /// @return A pointer to the Game instance.
    Game* getGame() {return game.get();}

    /// @brief Retrieves the current Game instance for the lobby. (Immutable version)
    /// @return A const pointer to the Game instance.
    const Game* getGame() const {return game.get();}
    
    /// @brief Checks if a player is in the lobby.
    /// @param playerId The ID of the player to check.
    /// @return True if the player is in the lobby, false otherwise.
    bool hasPlayer(int playerId) const;

    /// @brief Removes a player from the lobby.
    /// @param playerId The ID of the player to remove.
    /// @param reason The reason for the player's removal.
    bool playerExit(int playerId, const std::string& reason);

    /// @brief broadcasts current end turn validation
    /// @param playerId The ID of the player to send the message to.
    /// @param valid true if table is valid, false if not.
    void broadcastValidation(int playerId, bool valid) const;

    void markPlayerConnected(int playerId, bool connected);
    void setReconnectWindowOpen(bool open, int seconds);

    bool isReconnectWindowOpen() const {std::lock_guard<std::mutex> lock(lobbyMutex); return reconnectWindowOpen;}

    int getReconnectWindowSeconds() const {std::lock_guard<std::mutex> lock(lobbyMutex); return reconnectWindowSeconds;}

    int findDisconnectedPlayer(const std::string& username) const;

    void checkAIPlayers();

    bool hasOnlyAI() const;

    void tick();

private:
    /// @brief Unique identifier for the lobby
    std::string lobbyId;

    /// @brief Name of the lobby
    std::string lobbyName;

    /// @brief Password for the lobby
    std::string lobbyPassword;

    /// @brief ID of the host player
    int hostId;

    /// @brief Game settings: (rounds, timer, extreme mode)
    int roundNumber = 0;

    /// @brief Indicates if a match is currently active
    bool matchActive = false;

    /// @brief Map of player IDs to PlayerServerInfo objects
    std::map<int, PlayerServerInfo> players;

    /// @brief Current game settings: (rounds, timer, extreme mode)
    std::tuple<int, int, bool> settings {3, 60, false};

    /// @brief List of leaderboard entries for players
    std::vector<leaderboardEntry> leaderboardEntries;

    State lobbyState = State::WAITING;
    
    /// @brief Function for broadcasting messages to players
    BroadcasterFn broadcaster;
    
    /// @brief Mutex for synchronizing access to lobby data
    mutable std::mutex lobbyMutex;

    /// @brief Pointer to the current Game instance
    std::unique_ptr<Game> game;
    
    /// @brief Sets a new leaderboard entry for a player.
    /// @param playerId The ID of the player.
    /// @param playerName The name of the player.
    /// This method checks if the player already has a leaderboard entry. If not, it creates a new entry.
    void setNewPlayerLeaderboardEntry(int playerId, const std::string& playerName);

    /// @brief Removes a player's entry from the leaderboard.
    /// @param playerId The ID of the player whose leaderboard entry is to be removed.
    void removeLeaderboardEntry(int playerId);

    /// @brief Rebuilds the leaderboard according to the current players and settings
    void rebuildLeaderboard();

    bool reconnectWindowOpen = false;

    int reconnectWindowSeconds = 0;
};