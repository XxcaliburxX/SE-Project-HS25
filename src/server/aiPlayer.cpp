#include "aiPlayer.h"
#include <cstddef>
#include <iostream>
#include <thread>
#include <chrono>
#include "common/customTypes.h"
#include "highs/Highs.h"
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
Move AIPlayer::decideMove(TurnSnapshot& currentSnapshot, int playerId) {
    std::cout << "[AI " << playerId << "] Thinking (difficulty " << difficulty << ")...\n";
    
    //simulateThinking();
    
    return evaluateBestMove(currentSnapshot); 
}







///Generates all possible sets (groups and runs) from the given tile counts.
///Each set is represented as a pair of (list of tile_ids, point_value)
std::vector<std::pair<std::vector<int>,int>> generate_sets(std::vector<int> tiles){
    std::vector<std::pair<std::vector<int>,int>> sets; // (list of (set of tile_ids, point_value))
    int joker_id = 13*4; //last index is jokers
    int num_jokers = tiles[joker_id];
    
    //groups
    for(int height = 1; height <=13; height++){
        std::vector<int> occurrences; //list of (tile_id, occurence)
        for(int color = 0; color <4; color++){
            int tile_id = (height-1)*4 + color*13;
            int tile_occurence = tiles[tile_id];
            occurrences.push_back(tile_id);
        }

        for(int i=0;i<num_jokers;i++){//add jokers
            occurrences.push_back(joker_id);
        }

        //select 3 or 4 out of occurrences
        for(int i1 = 0; i1 < occurrences.size(); i1++){
            for(int i2 = i1+1; i2 < occurrences.size(); i2++){
                for(int i3 = i2+1; i3 < occurrences.size(); i3++){
                    std::vector<int> group = {occurrences[i1], occurrences[i2], occurrences[i3]};
                    sets.push_back(std::make_pair(group, 3*height));
                    //add 4th tile if possible
                    for(int i4 = i3+1; i4 < occurrences.size(); i4++){
                        std::vector<int> group4 = {occurrences[i1], occurrences[i2], occurrences[i3], occurrences[i4]};
                        sets.push_back(std::make_pair(group4, 4*height));
                    }
                }
            }
        }
    }

    //runs
    //todo
    return sets;
}
///Counts the occurrences of each tile and jokers in the given tile set.
///vector[0:4*13-1] : normal tiles
///vector[4*13] : jokers
std::vector<int> count_tiles(const std::vector<rummikub::common::Tile> &tiles){
    int jokers = 0;
    std::vector<int> normal_tiles(13*4,0);
    for(const rummikub::common::Tile &tile : tiles){
        if(tile.isJoker){
            jokers++;
        }else{
            int color = 0;
            switch(tile.color){
                case rummikub::common::TileColor::RED:color = 0;break;
                case rummikub::common::TileColor::BLUE:color = 1;break;
                case rummikub::common::TileColor::BLACK:color = 2;break;
                case rummikub::common::TileColor::YELLOW:color = 3;break;
                default:
                    std::cerr << "Error: Invalid tile color encountered in count_tiles.\n";
                break;
            }
            int index = (tile.number -1) *4 + color;
            if(index <0 || index >= normal_tiles.size())std::cerr << "Error: Invalid tile index encountered in count_tiles.\n";
            normal_tiles[index]++;
        }
    }
    normal_tiles.push_back(jokers);
    return normal_tiles;
}

std::vector<std::pair<int,int>>get_all_tile_ids(const std::vector<rummikub::common::Tile> &tiles)
{
    constexpr int JOKER_ID = 13 * 4;
    std::array<int, JOKER_ID + 1> counts{};
    counts.fill(0);

    for (const auto &tile : tiles) {
        int id;
        if (tile.isJoker) {
            id = JOKER_ID;
        } else {
            int color;
            switch (tile.color) {
                case rummikub::common::TileColor::RED:    color = 0; break;
                case rummikub::common::TileColor::BLUE:   color = 1; break;
                case rummikub::common::TileColor::BLACK:  color = 2; break;
                case rummikub::common::TileColor::YELLOW: color = 3; break;
                default:
                    std::cerr << "Invalid tile color\n";
                    continue;
            }
            id = (tile.number - 1) * 4 + color;
        }
        counts[id]++;
    }

    std::vector<std::pair<int,int>> result;
    result.reserve(53);

    for (int id = 0; id <= JOKER_ID; ++id) {
        if (counts[id] > 0)
            result.emplace_back(id, counts[id]);
    }
    return result;
}


std::vector<int> get_best_assignment(std::vector<std::pair<std::vector<int>,int>> sets, std::vector<std::pair<int,int>> optionals, std::vector<int> tiles_count){
    HighsModel model;
    model.lp_.num_col_ = sets.size() + optionals.size();
    model.lp_.num_row_ = 13*4 +1; //tile constraints + joker constraint
    model.lp_.sense_   = ObjSense::kMaximize;
    

    
    for(int i = 0; i < sets.size(); i++) {
        int points_per_set = sets[i].second;
        model.lp_.col_cost_.push_back(points_per_set);
        model.lp_.col_lower_.push_back(0);
        model.lp_.col_upper_.push_back(2); //there can be max 2 identical sets
    }
    for(int i = 0; i < optionals.size(); i++){
        model.lp_.col_cost_.push_back(0);
        model.lp_.col_lower_.push_back(0);
        model.lp_.col_upper_.push_back(optionals[i].second); //there can be max 2 identical tiles
    }

    for(int i = 0; i < 13*4 + 1; i++) {
        model.lp_.row_lower_.push_back(0);
        model.lp_.row_upper_.push_back(tiles_count[i]);
    }

    model.lp_.a_matrix_.format_ = MatrixFormat::kColwise;

    for(int i = 0; i < sets.size(); i++) {
        model.lp_.a_matrix_.start_.push_back(model.lp_.a_matrix_.index_.size());
        std::vector<int> &tile_ids = sets[i].first;
        int num_joker = 0;
        for(int tile_id : tile_ids) {
            if(tile_id == 13*4) {//joker
                num_joker++;
                continue; //handle jokers later
            }
            model.lp_.a_matrix_.index_.push_back(tile_id);
            model.lp_.a_matrix_.value_.push_back(1.0);
        }
        if(num_joker >0){
            model.lp_.a_matrix_.index_.push_back(13*4); //joker constraint
            model.lp_.a_matrix_.value_.push_back(num_joker);
        }
    }

    for(int i = 0; i < optionals.size(); i++){
        model.lp_.a_matrix_.start_.push_back(model.lp_.a_matrix_.index_.size());
        int tile_id = optionals[i].first;
        model.lp_.a_matrix_.index_.push_back(tile_id);
        model.lp_.a_matrix_.value_.push_back(1.0);
    }

    model.lp_.a_matrix_.start_.push_back(model.lp_.a_matrix_.index_.size());

    Highs highs;

    // Disable all HiGHS solver printing
    // highs.setOptionValue("output_flag", false);

    std::cout << "start" << std::endl;
    highs.passModel(model);
    highs.run();

    const HighsSolution& sol = highs.getSolution();
    std::cout << "end" << std::endl;

    for(int i=0;i<sol.col_value.size();i++){
        std::cout << "Variable " << i << " value: " << sol.col_value[i] << "\n";
        // if(sol.col_value[i] >0.5){
        //     std::cout << "Select set " << i << "\n";
        // }
    }

    return std::vector<int>();
}

void inital_meld_ilp(const TurnSnapshot& currentSnapshot, int playid) {
    std::cout << "Running initial meld ILP for player " << playid << std::endl;
    const std::vector<rummikub::common::Tile> &tiles = currentSnapshot.playerRacksCopy.at(playid);
    std::vector<int> tiles_count = count_tiles(tiles);
    std::vector<std::pair<std::vector<int>,int>> possible_sets = generate_sets(tiles_count);
    std::vector<std::pair<int,int>> all_tile_ids = get_all_tile_ids(tiles);
    
    //get_best_assignment(possible_sets, all_tile_ids, tiles_count);
}


void test_ip() {
    HighsModel model;

    model.lp_.num_col_ = 2;
    model.lp_.num_row_ = 3;
    model.lp_.sense_   = ObjSense::kMinimize;
    model.lp_.offset_  = 3;

    model.lp_.col_cost_  = {1.0, 1.0};
    model.lp_.col_lower_ = {0.0, 1.0};
    model.lp_.col_upper_ = {4.0, 1e30};

    model.lp_.row_lower_ = {-1e30, 5.0, 6.0};
    model.lp_.row_upper_ = {7.0, 15.0, 1e30};

    model.lp_.a_matrix_.format_ = MatrixFormat::kColwise;
    model.lp_.a_matrix_.start_  = {0, 2, 5};
    model.lp_.a_matrix_.index_  = {1, 2, 0, 1, 2};
    model.lp_.a_matrix_.value_  = {1.0, 3.0, 1.0, 2.0, 2.0};

    // Make both variables integer
    model.lp_.integrality_.assign(model.lp_.num_col_, HighsVarType::kInteger);

    Highs highs;

    // 🔇 Disable all HiGHS solver printing
    highs.setOptionValue("output_flag", false);

    highs.passModel(model);
    highs.run();

    const HighsSolution& sol = highs.getSolution();

    std::cout << "x0=" << sol.col_value[0]
              << " x1=" << sol.col_value[1] << "\n";

    highs.resetGlobalScheduler(true);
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

    inital_meld_ilp(snapshot, playerId);

    return move;
}

/**
* @brief AI Player tries to lay the first meld on the table.
* @param snapshot The current snapshot.
* @return The best move.
*/

Move AIPlayer::tryLayInitialMeld(const TurnSnapshot& snapshot) {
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