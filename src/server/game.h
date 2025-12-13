#pragma once

#include <vector>
#include <unordered_map>

#include "server/connectionManager.h"
#include "sockpp/tcp_socket.h"
#include "connectionInfo.h"
#include "messageHandler.h"
#include "reconnectManager.h"
#include "turnSnapshot.h"
#include "common/message.h"
#include <queue>
#include "common/tableSet.h"
#include "common/tile.h"

#include "server/playerServerInfo.h"
#include "server/ruleEngine.h"

/**
* @file game.h
* @brief Declaration of the Game class for managing game state and logic
*
* This header file contains the declaration of the Game class, which is responsible
* for managing the state of a Rummikub game instance on the server side.
*/

class Lobby;

class AIManager;

/**
 * @brief Tracks extreme mode scoring state for each player
 * @details Maintains accumulated points and running points during the game
 */
struct ExtremePlayerState {
    int playerId;
    int accumulatedExtremePoints = 0;  // Points earned from previous valid turns
    int runningExtremePoints = 0;       // Points from current turn (not yet confirmed)
    
    ExtremePlayerState() : playerId(-1) {}
    
    ExtremePlayerState(int id) 
        : playerId(id), accumulatedExtremePoints(0), runningExtremePoints(0) {}
    
    // Reset running points after turn is completed
    void resetRunning() {
        runningExtremePoints = 0;
    }
    
    // Add points earned this turn to accumulated
    void confirmTurnPoints(int pointsEarned) {
        accumulatedExtremePoints += pointsEarned;
        runningExtremePoints = 0;
    }
};


class Game{
    public:
        /**
        * @brief Constructs a Game object
        * @param lobby Pointer to the Lobby managing this game
        * @param playerOrders Vector of PlayerServerInfo representing the players in the game
        * @param connectionManager Pointer to the ConnectionManager for managing player connections
        * This constructor initializes the game state, including the tile pool, player orders,
        * and game settings based on the lobby configuration.
        */
        Game(Lobby* lobby, std::vector<PlayerServerInfo> playerOrders, ConnectionManager* connectionManager,bool extremeMode);//constructor
        
        /**
        * @brief Destructor for the Game class
        *
        * This destructor cleans up resources used by the Game instance.
        */
        ~Game();

        // Operations
        /// @brief Starts a new game by initializing the table, history, and player racks
        void start();

        /**
        * @brief Handles a player's request to end their turn.
        * @param playerId The ID of the player requesting to end their turn.
        */
        void endTurn(int playerId);

        /**
        * @brief Handles a player's request to draw a tile from the tile pool.
        * @param playerId The ID of the player requesting to draw a tile.
        */
        void drawTile(int playerId);

        //void handleTimerEnds(int playerId);

        /**
        * @brief Takes a snapshot of the current game state.
        * @return A TurnSnapshot object representing the current game state.
        */
        TurnSnapshot snapshot();

        /**
        * @brief Resets the game state to a previous turn snapshot.
        * @param playerId The ID of the player requesting the reset.
        */
        void resetTable(int playerId);
        //void computeResults();
        //void finishRound();

        /// @brief Creates a message representing the current game state for all players.
        /// @return A Message object containing the game state.
        Message create_gamestate_message();

        /// @brief Creates a private message representing the game state for a specific player.
        /// @param playerId The ID of the player for whom the message is created.
        /// @return A Message object containing the private game state.
        Message create_private_gamestate_message(int playerId);

        /// @brief Applies a client's proposed game state changes.
        /// @param senderId The ID of the player sending the new state.
        /// @param newTable The new table state proposed by the client.
        /// @param newRack The new rack state proposed by the client.
        /// @param errorTxt A string to hold any error messages.
        /// @return True if the state changes were applied successfully, false otherwise.
        bool applyClientState(int senderId, const std::vector<rummikub::common::TableSet>& newTable,
            const std::vector<rummikub::common::Tile>& newRack, std::string& errorTxt);
        
        /// @brief Removes a player from the game.
        /// @param playerId The ID of the player to remove.
        /// @return True if the game should end (less than 2 players remain), false otherwise.
        bool removePlayer(int playerId);

        /// @brief Broadcasts the current game state to all players in the game
        void broadcastState_to_all_players();

        /// @brief Pauses the game.
        /// @param disconnectId ID of the disconnected player
        /// @param timeoutSeconds duration of the pause window
        void pauseGame(int disconnectId, int timeoutSeconds);

        /// @brief Resumes the game after it has been paused
        void resumeGame();

        /// @brief getter of flag paused
        bool isPaused() const {return paused;}

        void checkAIPlayers();

        // needed for testing purposes
        void setTable(const std::vector<rummikub::common::TableSet>& newTable);
        const std::vector<rummikub::common::TableSet>& getTable() const;

        
        int calculateExtremePointsForCurrentTable();

    private:
        /// @brief Pointer to the Lobby managing this game
        Lobby* lobby;

        std::vector<rummikub::common::Tile> buildTilePool(std::size_t numPlayers, Lobby* lobby);

        bool isExtremeMode = false;
        
        /// @brief Pointer to the ConnectionManager for managing player connections
        ConnectionManager* connectionManager;
    public:
        /// @brief Vector of PlayerServerInfo representing the order of players in the game
        std::vector<PlayerServerInfo> playerOrders; 
    private:
        /// @brief Map tracking whether each player has completed their first meld
        std::unordered_map<int, bool> first_meld_done;

        /// @brief Pool of tiles available for drawing
        std::vector<Tile> tilePool;
    public:
        /// @brief Vector of TableSet objects representing the current state of the table
        std::vector<rummikub::common::TableSet> table;

        /// @brief ID of the current player
        int currentPlayerId;
    private:
        /// @brief Current turn number
        int turnNumber;

        /// @brief Timestamp when the current turn's timer ends
        long timerEnds;

        /// @brief History of turns
        std::vector<TurnSnapshot> history;

        /// @brief Pointer to the rule engine
        RuleEngine* ruleEngine;

        /// @brief Pointer to the AI manager
        AIManager* aiManager;

        /// @brief Timestamp when the game started
        long startedAt;

        /// @brief Timestamp when the game ended
        long endedAt;

        /// @brief flag set to true if the game is currently paused
        bool paused = false;

        /// @brief remaining seconds of timer of current turn when paused
        int pausedRemainingSeconds = 0;
        
        /// @brief Resets the game to the previous snapshot.
        /// @param turnsnapshot The TurnSnapshot object representing the state to reset to.
        void reset_game_to(TurnSnapshot turnsnapshot);

        /// @brief Advances the game to the next player's turn.
        void advance_to_next_player();

        // Extreme mode state tracking
        std::map<int, ExtremePlayerState> extremePlayerStates;  // Maps playerId → state
};

