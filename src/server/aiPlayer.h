#pragma once

// #include <SFML/Network.hpp>
#include <string>
#include "server/turnSnapshot.h"
#include "common/tile.h"
#include "common/tableSet.h"
#include <bitset>

/**
 * @class AIPlayer
 * @brief Represents an AI-controlled player that decides moves based on the game state.
 *
 * The AIPlayer evaluates the current turn snapshot and chooses a suitable action
 * such as laying tiles, drawing a tile, or ending the turn. Different difficulty 
 * settings influence the behavior and reaction speed of the AI.
 */

struct Move {
    /// @brief Types of moves an AI can perform.
    enum Type { LAY_TILES, DRAW_TILE, END_TURN, INVALID } type;
    std::vector<rummikub::common::Tile> rackTiles;
    std::vector<rummikub::common::TableSet> newSets;
};

class AIPlayer {
    public:
        /**
        * @brief Constructs a new AI player.
        * @param playerId Unique identifier for the AI player.
        * @param difficulty Difficulty level influencing AI behavior and delays.
        */
        AIPlayer(int playerId, int difficulty);

        ///@brief Destructor
        ~AIPlayer();

        // Getters --> needed?
        // int getId() const;
        // const std::string& getName() const;

        // Add AI logic methods here
        /**
        * @brief Computes and executes the AI's next move based on the current snapshot.
        * @param currentSnapshot Current state of the game turn.
        */
        Move decideMove(TurnSnapshot& currentSnapshot);

    private:
        /// @brief Unique identifier for the AI player.
        int playerId;

        /// @brief Difficulty level (affects decision-making speed and strategy).
        int difficulty;

        /// @brief The move the AI intends to make.
        Move goal;

        /// @brief current state of the AI
        enum State { MOVING, IDLE } state = IDLE;

        ///last move time
        long long last_move_time = 0;

        // Decision helpers
        // TODO: Discuss helpers


        /**
        * @brief Evaluates the best possible move for the current snapshot.
        * @param snapshot Immutable view of the current game state.
        * @return The best move found.
        */
        Move evaluateBestMove(const TurnSnapshot& snapshot);

        /// @brief Attempts to lay the initial meld if possible.
        Move tryLayInitialMeld(const TurnSnapshot& snapshot);

        /// @brief Attempts to lay additional tiles after the initial meld.
        Move tryLayAdditional(const TurnSnapshot& snapshot);

        /// @brief Attempts to rearrange existing table sets to enable new plays.
        Move tryRearrange(const TurnSnapshot& snapshot);
        
        /// @brief Simulates thinking time depending on difficulty. (Realism effect).
        void simulateThinking();

        /**
        * @brief Groups tiles by color and number for easier meld detection.
        * @param tiles The tiles to group.
        * @return A vector of grouped tiles.
        */
        std::vector<std::vector<rummikub::common::Tile>> group(const std::vector<rummikub::common::Tile> tiles);

        /**
        * @brief Attempts to lay additional tiles once, returning the move if successful.
        * @param hand The AI player's current hand of tiles.
        * @param table The current sets on the table.
        * @return The move if successful, otherwise a move indicating no action.
        */
        Move tryLayAdditional_once(const std::vector<rummikub::common::Tile> hand, const std::vector<rummikub::common::TableSet> table);

        bool collision(const std::vector<rummikub::common::TableSet>& sets, const rummikub::common::TableSet& test_set, int newpos);

        void make_board_position_prettier(const TurnSnapshot& currentSnapshot, Move& move);

        Move move_one_stone(TurnSnapshot& snapshot);
};