#pragma once

#include <vector>
#include <map>
#include "aiPlayer.h"
#include "game.h"
/**
* @file aiManager.h
* @brief Declaration of the AIManager class for managing AI players.
*/


/**
 * @class AIManager
 * @brief Manages all AI players participating in a game.
 *
 * The AIManager is responsible for creating, removing, and coordinating AI players.
 * It can take over disconnected human players and release control back to them.
 */
class AIManager {
    public:
        /**
        * @brief Constructs a new AI manager.
        * @param active Whether the AI manager is currently active.
        * @param aiPlayers Initial mapping of player IDs to AIPlayer instances.
        */
        AIManager(bool active, std::map<int, AIPlayer*> aiPlayers, Game* game);

        /// @brief Destructor that handles cleanup of managed AI players.
        ~AIManager();

        // Operations
        /**
        * @brief Registers a new AI player.
        * @param playerId ID of the player to become AI-controlled.
        * @param difficulty Difficulty setting for the AI player.
        */
        void registerAIPlayer(int playerId, int difficulty);

        /**
        * @brief Removes an AI player from management.
        * @param playerId ID of the AI player to remove.
        */
        void unregisterAIPlayer(int playerId);

        /**
        * @brief Assigns AI control to a player who disconnected.
        * @param playerId ID of the disconnected player.
        */
        void takeOver(int playerId);

        /**
        * @brief Restores control of a previously AI-managed player back to a human.
        * @param playerId ID of the player to release.
        */
        void release(int playerId);

        /**
        * @brief Executes the AI player's move logic.
        * @param playerId ID of the AI player performing the move.
        */
        void makeMove(int playerId);

    private:
        /// @brief Indicates whether the AI manager is currently active.
        bool active;

        /// @brief Maps player IDs to their associated AIPlayer instances.
        std::map<int, AIPlayer*> aiPlayers;

        Game* game;

        /**
        * @brief Makes a move for the specified AI player prettier by adjusting table set positions.
        * @param move The move to adjust.
        */
        void make_board_position_prettier(Move& move);
};