#include "aiPlayer.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <algorithm>
#include <random>

/**
* @brief Creates an AI Player.
* @param id Unique AI Player ID
* @param diff Denotes AI Player's difficulty setting
*/
AIPlayer::AIPlayer(int id, int diff) 
    : playerId(id), difficulty(diff) {}

AIPlayer::~AIPlayer() {}

/**
* @brief Function decides the best move based on the most recent snapshot.
* @param currentSnapshot The most recent snapshot.
*/
void AIPlayer::decideMove(TurnSnapshot& currentSnapshot) {
    std::cout << "[AI " << playerId << "] Thinking (difficulty " << difficulty << ")...\n";
    
    simulateThinking();
    
    Move move = evaluateBestMove(currentSnapshot);
    
    // TODO: Implement snapshots
    switch (move.type) {
        case Move::LAY_TILES:
            std::cout << "[AI " << playerId << "] Laying " << move.tilesToLay.size() << " tiles\n";
            // Apply move to snapshot
            // currentSnapshot.applyLayTiles(move.tilesToLay, move.newSets);
            break;
            
        case Move::DRAW_TILE:
            std::cout << "[AI " << playerId << "] Drawing a tile\n";
            // currentSnapshot.applyDrawTile();
            break;
            
        case Move::END_TURN:
            std::cout << "[AI " << playerId << "] Ending turn\n";
            // currentSnapshot.applyEndTurn();
            break;
    }
}

/**
* @brief Computes the optimal move based on the snapshot provided.
* @param snapshot The current snapshot.
* @return The best move.
*/

AIPlayer::Move AIPlayer::evaluateBestMove(const TurnSnapshot& snapshot) {
    // Strategy priority:
    // 1. Try initial meld (if not done yet)
    // 2. Try to lay tiles from hand
    // 3. Try rearranging table (harder difficulties)
    // 4. Draw a tile
    
    Move move;
    
    // Check if player has done initial meld
    // if (!snapshot.hasPlayerMelded(playerId)) {
    //     move = tryLayInitialMeld(snapshot);
    //     if (move.type != Move::DRAW_TILE) return move;
    // }
    
    // Try laying additional tiles
    move = tryLayAdditional(snapshot);
    if (move.type != Move::DRAW_TILE) return move;
    
    // Hard AI tries rearranging
    if (difficulty >= 3) {
        move = tryRearrange(snapshot);
        if (move.type != Move::DRAW_TILE) return move;
    }
    
    // Default: draw a tile
    move.type = Move::DRAW_TILE;
    return move;
}

/**
* @brief AI Player tries to lay the first meld on the table.
* @param snapshot The current snapshot.
* @return The best move.
*/

AIPlayer::Move AIPlayer::tryLayInitialMeld(const TurnSnapshot& snapshot) {
    Move move;
    move.type = Move::DRAW_TILE; // default to draw if can't meld
    
    // TODO: Get player's tiles from snapshot
    // std::vector<Tile> hand = snapshot.getPlayerHand(playerId);
    
    // TODO: Find combinations >= 30 points
    // Use RuleEngine or similar to validate sets
    
    return move;
}

/**
* @brief Function for trying any move that isn't the first move.
* @param snapshot The current snapshot.
* @return The best move.
*/
AIPlayer::Move AIPlayer::tryLayAdditional(const TurnSnapshot& snapshot) {
    Move move;
    move.type = Move::DRAW_TILE;
    
    // TODO: Try to add tiles to existing table sets
    // TODO: Find Tile that extends runs/groups on table

    // We need to discuss how to structure AI Player, it is not Priority #1 though

    // std::vector<TableSet> tableSets = snapshot.getTableSets();
    // std::vector<Tile> hand = snapshot.getPlayerHand(playerId);
    
    // Example: find a tile that extends a run or group
    // for (auto& tile : hand) {
    //     for (auto& set : tableSets) {
    //         if (canAddToSet(tile, set)) {
    //             move.type = Move::LAY_TILES;
    //             move.tilesToLay.push_back(tile);
    //             return move;
    //         }
    //     }
    // }
    
    return move;
}

/**
* @brief Function tries to rearrange the tiles placed on the table.
* @param snapshot The current snapshot.
* @return The best move.
*/

AIPlayer::Move AIPlayer::tryRearrange(const TurnSnapshot& snapshot) {
    Move move;
    move.type = Move::DRAW_TILE;
    
    // Advanced: try rearranging table to place more tiles
    // Only for hard difficulty
    
    return move;
}

/**
* @brief Simple time-delay function to simulate the thinking time of different difficulties of AI Players.
*/
void AIPlayer::simulateThinking() {
    int delayMs = 0;
    switch (difficulty) {
        case 1: delayMs = 200 + (rand() % 300); break;  // 200-500ms
        case 2: delayMs = 500 + (rand() % 500); break;  // 500-1000ms
        case 3: delayMs = 800 + (rand() % 700); break;  // 800-1500ms
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
}