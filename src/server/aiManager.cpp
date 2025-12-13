#include "aiManager.h"
#include "common/tableSet.h"
#include "server/turnSnapshot.h"
/**
* @file aiManager.cpp
* @brief Implementation of the AIManager class for managing AI players.
*/

/**
* @brief Constructs an AIManager.
* @param active Whether AI management is active
* @param aiPlayers A map of player IDs to their corresponding AIPlayer instances
* @param game Pointer to the current game instance
*/
AIManager::AIManager(bool active, std::map<int, AIPlayer*> aiPlayers, Game* game){
    this->active = active;
    this->aiPlayers = std::move(aiPlayers);
    this->game = game;
}

/// @brief Destructor for AIManager, cleans up AIPlayer instances
AIManager::~AIManager(){
    for (auto& [id, ai] : aiPlayers) {
        delete ai;
    }
}

/**
* @brief Registers a new AI player
* @param playerId The ID of the player to register as AI
* @param difficulty The difficulty level of the AI player
*/
void AIManager::registerAIPlayer(int playerId, int difficulty){
    if (aiPlayers.find(playerId) != aiPlayers.end()) {
        return; // already registered
    }

    AIPlayer* newAI = new AIPlayer(playerId, difficulty);
    aiPlayers[playerId] = newAI;
}

/**
* @brief Unregisters an AI player
* @param playerId The ID of the player to unregister
*/
void AIManager::unregisterAIPlayer(int playerId) {
    auto it = aiPlayers.find(playerId);
    if (it != aiPlayers.end()) {
        delete it->second;
        aiPlayers.erase(it);
    }
}

/**
* @brief Takes over a player as an AI
* @param playerId The ID of the player to take over
*/
void AIManager::takeOver(int playerId){
    registerAIPlayer(playerId, 1);
}

/**
* @brief Releases control of a player from AI
* @param playerId The ID of the player to release
*/
void AIManager::release(int playerId){
    unregisterAIPlayer(playerId);
}

/**
* @brief Makes a move for the specified AI player
* @param playerId The ID of the AI player to make a move for
*/
void AIManager::makeMove(int playerId){
    auto it = aiPlayers.find(playerId);
    if (it != aiPlayers.end()) {
        TurnSnapshot snapshot = game->snapshot();
        Move move = it->second->decideMove(snapshot);

        // Apply the move to the game
        if(move.type == Move::END_TURN){
            for(const auto& tile : move.rackTiles){
                std::cout << "[AI " << playerId << "] Tile in rack: " << tile.id << "\n";
            }
            std::cout << "[AI " << playerId << "] Ending turn.\n";
            std::string errorTxt;
            game->applyClientState(playerId, move.newSets, move.rackTiles, errorTxt);
            std::cout << errorTxt << std::endl;
            game->broadcastState_to_all_players();
            game->endTurn(playerId);
        }
        else if(move.type == Move::DRAW_TILE){
            std::cout << "[AI " << playerId << "] Drawing a tile.\n";
            //game->resetTable(playerId);
            game->endTurn(playerId);
        }
        else if(move.type == Move::LAY_TILES) {
            std::cout << "[AI " << playerId << "] Laying tiles.\n";
            std::string errorTxt;
            game->applyClientState(playerId, move.newSets, move.rackTiles, errorTxt);
            std::cout << errorTxt << std::endl;
            game->broadcastState_to_all_players();
        }
    }
}

/**
* @brief Checks for collisions of table sets at a given position
* @param sets The current table sets
* @param test_set The table set to test for collisions
* @param newpos The new position to test
* @return True if there is a collision, false otherwise
*/
bool collision(const std::vector<rummikub::common::TableSet>& sets, const rummikub::common::TableSet& test_set, int newpos){
    int leftest_setpos = newpos;
    int rightest_setpos = newpos + test_set.size() - 1;

    // 1 gap
    leftest_setpos--;
    rightest_setpos++;

    for(const auto& other_set : sets){
        if(&test_set == &other_set) continue;
        int leftest_other_setpos = other_set.position;
        int rightest_other_setpos = other_set.position + other_set.size() - 1;
        if(!(rightest_setpos < leftest_other_setpos || leftest_setpos > rightest_other_setpos)){
            return true;
        }
    }
    return false;
}

static constexpr int POS_MULT = 100000; // pos encoding
void AIManager::make_board_position_prettier(Move& move){
    for(rummikub::common::TableSet& set : move.newSets){
        if(collision(move.newSets, set, set.position)){
            bool resolved = false;
            for(int x_pos = 0; x_pos < 15; x_pos++){
                for(int y_pos = 0; y_pos < 6; y_pos++){
                    int test_pos = y_pos * POS_MULT + x_pos;
                    if(!collision(move.newSets, set, test_pos)){
                        set.position = test_pos;
                        resolved = true;
                        break;
                    }
                }
                if(resolved) break;
            }
        }
    }
}