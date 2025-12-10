#include "aiPlayer.h"
#include "common/tableSet.h"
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
Move AIPlayer::decideMove(TurnSnapshot& currentSnapshot) {
    std::cout << "[AI " << playerId << "] Thinking (difficulty " << difficulty << ")...\n";
    
    //simulateThinking();
    
    return evaluateBestMove(currentSnapshot); 
}

/**
* @brief Computes the optimal move based on the snapshot provided.
* @param snapshot The current snapshot.
* @return The best move.
*/

Move AIPlayer::evaluateBestMove(const TurnSnapshot& snapshot) {
    // Strategy priority:
    // 1. Try initial meld (if not done yet)
    // 2. Try to lay tiles from hand
    // 3. Try rearranging table (harder difficulties)
    // 4. Draw a tile
    
    Move move;
    
    // Check if player has done initial meld
    if (!snapshot.first_meld_done.at(playerId)) {
        move = tryLayInitialMeld(snapshot);
        if (move.type != Move::DRAW_TILE) return move;
    }
    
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

Move AIPlayer::tryLayInitialMeld(const TurnSnapshot& snapshot) {

    //greedy algorithm
    std::vector<rummikub::common::Tile> hand = snapshot.playerRacksCopy.at(playerId);

    std::vector<std::vector<rummikub::common::Tile>> sets;
    //groups (same height)
    for(int height = 13; height >=1; height--){//try higher first
        std::vector<rummikub::common::Tile> sameHeight;
        int jokersCount = 0;
        for(const auto& tile : hand){
            if(tile.isJoker){
                jokersCount++;
            }
            if(tile.number == height || tile.isJoker){
                sameHeight.push_back(tile);
            }
        }

        //if same height contains 3 or 4 different colors, meld it
        std::set<rummikub::common::TileColor> colorsSeen;
        for(const auto& tile : sameHeight){
            if(!tile.isJoker){
                colorsSeen.insert(tile.color);
            }
        }
        if(colorsSeen.size() >=3){
            //create group meld
            std::vector<rummikub::common::Tile> group;
            for(const auto& tile : sameHeight){
                if(tile.isJoker)continue;
                if(colorsSeen.contains(tile.color)){
                    group.push_back(tile);
                    hand.erase(std::remove(hand.begin(), hand.end(), tile), hand.end());
                    colorsSeen.erase(tile.color);
                }
            }
            sets.push_back(group);
            
            height++;
            continue;
        }
        //if same height contains jokers try to make meld of size 3
        int jokers_needed = 3 - colorsSeen.size();
        if(jokers_needed <= jokersCount){
            std::vector<rummikub::common::Tile> group;
            for(const auto& tile : sameHeight){
                if(tile.isJoker){
                    if(jokers_needed >0){
                        group.push_back(tile);
                        hand.erase(std::remove(hand.begin(), hand.end(), tile), hand.end());
                        jokers_needed--;
                    }
                    continue;
                }
                if(colorsSeen.contains(tile.color)){
                    group.push_back(tile);
                    hand.erase(std::remove(hand.begin(), hand.end(), tile), hand.end());
                    colorsSeen.erase(tile.color);
                }
            }
            sets.push_back(group);
            height++;
            continue;
        }

    }

    bool set_found;
    do {
        set_found = false;
        int num_jokers = 0;
        for(const auto& tile : hand){
            if(tile.isJoker)num_jokers++;
        }
        for(int num_jokers_allowed=0; num_jokers_allowed<=num_jokers; num_jokers_allowed++){
            for(int colorInt = 0; colorInt <=3; colorInt++){
                std::vector<bool> found(13, false);
                for(const auto& tile : hand){
                    if(tile.isJoker)continue;
                    if(static_cast<int>(tile.color) == colorInt){
                        found[tile.number -1] = true;
                    }
                }
                int length = 0;
                int skipped = 0;
                for(int start = 13; start >=0; start--){//try higher first
                    if(start != 0 && found[start-1]){
                        length++;
                    }else{
                        if(skipped < num_jokers_allowed){
                            skipped++;
                            length++;
                            continue;
                        }
                        if(length >=3){
                            std::vector<rummikub::common::Tile> run;
                            for(int n = start+1; n < start+1 + length; n++){
                                if(found[n-1]){
                                    //don't use joker (since tile exists)
                                    for(const auto& tile : hand){
                                        if(tile.isJoker)continue;
                                        if(static_cast<int>(tile.color) == colorInt && tile.number == n){
                                            run.push_back(tile);
                                            hand.erase(std::remove(hand.begin(), hand.end(), tile), hand.end());
                                            break;
                                        }
                                    }
                                }else{
                                    //use joker
                                    for(const auto& tile : hand){
                                        if(tile.isJoker){
                                            run.push_back(tile);
                                            hand.erase(std::remove(hand.begin(), hand.end(), tile), hand.end());
                                            break;
                                        }
                                    }
                                }
                            }
                            sets.push_back(run);
                            set_found = true;
                            break;
                        }
                        length = 0;
                    }
                }
                if(set_found){
                    break;
                }
            }
            if(set_found){
                break;
            }
        }
    }while(set_found);


    // //print groups for debugging
    // std::cout << sets.size() << " groups found so far\n";
    // for(const auto& g : sets){
    //     std::cout << "[AI " << playerId << "] Found group meld: ";
    //     for(const auto& t : g){
    //         std::cout << t.id << " ";
    //     }
    //     std::cout << "\n";
    // }

    // std::cout << "left" << std::endl;
    // std::sort(hand.begin(), hand.end());
    // for(auto tile : hand){
    //     std::cout << tile.id << " ";
    // }

    if(sets.empty()){
        //no melds found
        Move move;
        move.type = Move::END_TURN;
        if(random()%10 == 0){
            move.type = Move::DRAW_TILE;
        }
        return move;
    }

    Move move;
    move.rackTiles = hand;
    move.type = Move::LAY_TILES;
    move.newSets = snapshot.tableCopy;
    for(const auto& set : sets){
        rummikub::common::TableSet tableSet;
        tableSet.id = "AI_MELD" + std::to_string(rand());
        tableSet.tiles = set;
        //detect type... if two same => group else run
        {
            bool isGroup = true;
            std::set<int> numbersSeen;
            for(const auto& tile : set){
                if(tile.isJoker)continue;
                if(numbersSeen.contains(tile.number)){
                    isGroup = true;
                    break;
                }else{
                    numbersSeen.insert(tile.number);
                }
            }
            if(isGroup){
                tableSet.type = rummikub::common::TableSetType::GROUP;
            }else {
                tableSet.type = rummikub::common::TableSetType::RUN;
            }
        }
        move.newSets.push_back(tableSet);
    }

    return move;
}

/**
* @brief Function for trying any move that isn't the first move.
* @param snapshot The current snapshot.
* @return The best move.
*/
Move AIPlayer::tryLayAdditional(const TurnSnapshot& snapshot) {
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

Move AIPlayer::tryRearrange(const TurnSnapshot& snapshot) {
    Move move;
    move.type = Move::DRAW_TILE;
    
    // Advanced: try rearranging table to place more tiles
    // Only for hard difficulty
    
    return move;
}

/**
* @brief Simple time-delay function to simulate the thinking time of different difficulties of AI Players.
*/
void AIPlayer::simulateThinking() {//TODO this should be done in a nonblocking way
    int delayMs = 0;
    switch (difficulty) {
        case 1: delayMs = 200 + (rand() % 300); break;  // 200-500ms
        case 2: delayMs = 500 + (rand() % 500); break;  // 500-1000ms
        case 3: delayMs = 800 + (rand() % 700); break;  // 800-1500ms
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
}