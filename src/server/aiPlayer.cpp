#include "aiPlayer.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <algorithm>
#include <random>
#include "server/ruleEngine.h"
#include "server/turnSnapshot.h"
#include "common/tableSet.h"

/**
* @file aiPlayer.cpp
* @brief Implementation of the AIPlayer class for AI-controlled players.
*/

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
    long long current_time = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    if(current_time - last_move_time < 1000){
        //prevent too fast moves
        return Move{Move::INVALID, {}, {}};
    }
    last_move_time = current_time;
    
    if(state == IDLE){
        std::cout << "[AI " << playerId << "] Thinking (difficulty " << difficulty << ")...\n";
        if(currentSnapshot.currentPlayerId != playerId){
            return Move{Move::INVALID, {}, {}};
        }
        goal = evaluateBestMove(currentSnapshot);

        if(goal.type != Move::DRAW_TILE){
            make_board_position_prettier(currentSnapshot, goal);
        }
        state = MOVING;

        return Move{Move::INVALID, {}, {}};
    }
    std::cout << "[AI " << playerId << "] Executing move...\n";

    if(goal.type == Move::DRAW_TILE){
        state = IDLE;
        return goal;
    }

    Move move = move_one_stone(currentSnapshot);
    
    if(move.type == Move::END_TURN){
        state = IDLE;
    }
    
    return move; 
}

Move AIPlayer::move_one_stone(TurnSnapshot& snapshot){
    
    //set that we wanna place
    rummikub::common::TableSet new_set;
    bool target_set_found = false;
    for(const rummikub::common::TableSet& set : goal.newSets){
        bool found = false;
        for(const rummikub::common::TableSet& existing_set : snapshot.tableCopy){
            if(rummikub::common::has_same_tiles(set, existing_set)){
                found = true;
                break;
            }
        }
        if(!found){
            new_set = set;
            target_set_found = true;
            break;
        }
    }
    if(!target_set_found){
        //no more sets to place --> end turn
        return goal;
    }

    std::vector<rummikub::common::TableSet> newtable = snapshot.tableCopy;

    //delete tileids in set from table
    for(const auto& tile : new_set.tiles){
        for(auto& set : newtable){
            bool tile_found = false;
            int tile_index = -1;
            for(int i=0;i<set.tiles.size();i++){
                if(set.tiles[i].id == tile.id){
                    tile_found = true;
                    tile_index = i;
                    break;
                }
            }
            if(!tile_found)continue;

            if(tile_index == 0){
                //remove from front
                set.tiles.erase(set.tiles.begin());
                set.position +=1;
            }else if(tile_index == set.tiles.size()-1){
                //remove from back
                set.tiles.pop_back();
            }else{
                //split set
                rummikub::common::TableSet new_split_set;
                new_split_set.id = set.id + "_split";
                new_split_set.position = set.position + tile_index + 1;
                for(int j=tile_index+1;j<set.tiles.size();j++){
                    new_split_set.tiles.push_back(set.tiles[j]);
                }
                set.tiles.erase(set.tiles.begin() + tile_index, set.tiles.end());
                newtable.push_back(new_split_set);
            }
        }
    }

    newtable.push_back(new_set);

    Move move;
    move.type = Move::LAY_TILES;
    move.rackTiles = snapshot.playerRacksCopy.at(playerId);
    move.newSets = newtable;
    return move;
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
        return tryLayInitialMeld(snapshot);
    }else{
        return tryLayAdditional(snapshot);
    }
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

    if(sets.empty()){
        //no melds found
        Move move;
        move.type = Move::DRAW_TILE;
        return move;
    }

    RuleEngine ruleEngine(30, false);
    int score = 0;
    for(const auto& set : sets){
        rummikub::common::TableSet tableSet;
        tableSet.tiles = set;
        if(ruleEngine.isValidGroup(tableSet)){
            tableSet.type = rummikub::common::TableSetType::GROUP;
        } else {
            tableSet.type = rummikub::common::TableSetType::RUN;
        }
        score += ruleEngine.calculateSetPoints(tableSet);
    }
    if(score < ruleEngine.getMinMeldPoints()){
        //not enough points
        Move move;
        move.type = Move::DRAW_TILE;
        return move;
    }

    Move move;
    move.rackTiles = hand;
    move.type = Move::END_TURN;
    move.newSets = snapshot.tableCopy;
    for(const auto& set : sets){
        rummikub::common::TableSet tableSet;
        tableSet.id = "AI_MELD" + std::to_string(rand()) + std::to_string(rand());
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
    Move move = tryLayAdditional_once(snapshot.playerRacksCopy.at(playerId), snapshot.tableCopy);
    if(move.type != Move::END_TURN){
        return move;
    }
    
    while(true){
        Move new_move = tryLayAdditional_once(move.rackTiles, move.newSets);
        if(new_move.type == Move::END_TURN){
            move = new_move;
        } else {
            break;
        }
    }

    return move;
}


/**
* @brief Function is trying to make exactly one move of laying additional tiles.
* @param hand The AI Player's current hand.
* @param table The current table sets.
* @return move
*/

Move AIPlayer::tryLayAdditional_once(const std::vector<rummikub::common::Tile> hand, const std::vector<rummikub::common::TableSet> table) {
    if(hand.empty()){
        Move move;
        move.type = Move::DRAW_TILE;
        return move;
    }

    for(int i=0;i<1000;i++){
        std::vector<rummikub::common::Tile> tiles_to_rearrange;

        std::vector<rummikub::common::Tile> tiles_from_rack;
        int num_tiles_from_rack = random() % 4 + 1;
        //int num_tiles_from_rack = 1;
        for(int j=0;j<num_tiles_from_rack;j++){
            int tile_index = random() % hand.size();
            if(std::find(tiles_from_rack.begin(), tiles_from_rack.end(), hand[tile_index]) != tiles_from_rack.end()){
                continue;
            }
            tiles_from_rack.push_back(hand[tile_index]);
            tiles_to_rearrange.push_back(hand[tile_index]);
        }

        int num_sets_from_table = random() % 5;
        // int num_sets_from_table = 1;
        std::vector<std::string> set_ids_from_table;
        for(int j=0;j<num_sets_from_table;j++){
            if(table.empty()){
                break;
            }
            int set_index = random() % table.size();
            if(std::find(set_ids_from_table.begin(), set_ids_from_table.end(), table[set_index].id) != set_ids_from_table.end()){
                continue;
            }
            set_ids_from_table.push_back(table[set_index].id);
            for(const auto& tile : table[set_index].tiles){
                tiles_to_rearrange.push_back(tile);
            }
        }
            
        // for(const auto& tile : tiles_to_rearrange){
        //     std::cout << "[AI " << playerId << "] Considering tile " << tile.id << " in tryLayAdditional\n";
        // }

        std::vector<std::vector<rummikub::common::Tile>> groups = group(tiles_to_rearrange);
        if(groups.empty()){
            continue;
        }
        // std::cout << "[AI " << playerId << "] Grouping found in tryLayAdditional\n";

        
        std::vector<rummikub::common::Tile> new_rack;
        for(const auto& tile : hand){
            if(std::find(tiles_from_rack.begin(), tiles_from_rack.end(), tile) == tiles_from_rack.end()){
                new_rack.push_back(tile);
            }
        }
        
        std::vector<rummikub::common::TableSet> newSets;
        for(const auto& set : table){
            if(std::find(set_ids_from_table.begin(), set_ids_from_table.end(), set.id) == set_ids_from_table.end()){
                newSets.push_back(set);
            }
        }

        for(const auto& group : groups){
            rummikub::common::TableSet tableSet;
            tableSet.id = "AI_Play" + std::to_string(rand());
            tableSet.tiles = group;
            //detect type... if two same => group else run
            {
                bool isGroup = true;
                std::set<int> numbersSeen;
                for(const auto& tile : group){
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
            newSets.push_back(tableSet);
        }


        Move move;
        move.type = Move::END_TURN;
        move.rackTiles = new_rack;
        move.newSets = newSets;
        return move;
    }
    // std::cout << "[AI " << playerId << "] No grouping found in tryLayAdditional\n";
    

    Move move;
    move.type = Move::DRAW_TILE;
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

    //TODO implement/delete
    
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


/**
* @brief Function to add possible groups that can be formed from the remaining tiles.
* @param groups All possible groups that can be formed.
* @param tiles_left Tiles that are not yet used in any group.
* @param possible output: Groups that can be formed from the remaining tiles.
*/
void add_possible(std::vector<std::bitset<128>> &groups, std::bitset<128>  &tiles_left, std::vector<std::bitset<128>> &possible){
    for(std::bitset<128> &group: groups){
        if((group & tiles_left) == group){
            possible.push_back(group);
        }
    }
}

/**
* @brief Simple time-delay function to simulate the thinking time of different difficulties of AI Players.
* @param possible_groups All possible groups that can be formed.
* @param tiles_left Tiles that are not yet used in any group.
* @param solution output: The resulting groups that use all tiles.
* @return true if a valid grouping is found, false otherwise.
*/
bool generate_used_groups(std::vector<std::bitset<128>> &possible_groups, const std::bitset<128> tiles_left, std::vector<std::bitset<128>> &solution){

    for(std::bitset<128> &group: possible_groups){
        std::vector<std::bitset<128>> next_possible;
        std::bitset<128> next_tiles_left = tiles_left & (~group);
        add_possible(possible_groups, next_tiles_left, next_possible);
        if(next_possible.empty()){
            if(next_tiles_left.none()){
                solution.push_back(group);
                return true;
            }else{
                continue;
            }
        }
        bool success = generate_used_groups(next_possible, next_tiles_left, solution);
        if(success){
            solution.push_back(group);
            return true;
        }
    }
    return false;
}

/// @brief Groups tiles into valid sets (runs or groups) using backtracking.
/// @param tiles The tiles to be grouped.
/// @return A vector of grouped tiles, or an empty vector if no grouping is possible.
std::vector<std::vector<rummikub::common::Tile>> AIPlayer::group(std::vector<rummikub::common::Tile> tiles){;

    if (tiles.size() > 128) {
        // Too many tiles to handle with the current implementation.
        std::cerr << "[AI " << playerId << "] Too many tiles to group: " << tiles.size() << "\n";
        return {};
    }

    std::sort(tiles.begin(), tiles.end(), [](const rummikub::common::Tile &a, const rummikub::common::Tile &b){
        if(a.isJoker != b.isJoker){
            return !a.isJoker; //non-joker first
        }
        if(a.number != b.number){
            return a.number < b.number;
        }
        return a.color < b.color;
    });
    std::bitset<128> tiles_left;//tiles that are not used yet
    for(int i=0;i<tiles.size(); i++){
        tiles_left.set(i,true);
    }

    //build all possible groups
    std::vector<std::bitset<128>> possible_groups;//bits correspond to index into tiles
    {
        //100^5 combinations worst case
        RuleEngine ruleEngine(30, false);

        for(int p1 = 0; p1 < tiles.size(); p1++){
            for(int p2 = p1+1; p2 < tiles.size(); p2++){
                if(!tiles[p1].isJoker && !tiles[p2].isJoker){
                    if(tiles[p1].color == tiles[p2].color){
                        if(tiles[p1].number != tiles[p2].number - 1){
                            // std::cout << "[AI " << playerId << "] Skipping because not consecutive: " << tiles[p1].id << " " << tiles[p2].id << "\n";
                            continue;
                        }
                    }else{
                        if(tiles[p1].number != tiles[p2].number){
                            // std::cout << "[AI " << playerId << "] Skipping because numbers do not match: " << tiles[p1].id << " " << tiles[p2].id << "\n";
                            continue;
                        }
                    }
                }
                for(int p3 = p2+1; p3 < tiles.size(); p3++){
                    // std::cout << "[AI " << playerId << "] Considering combination: " << tiles[p1].id << " " << tiles[p2].id << " " << tiles[p3].id << "\n";
                    rummikub::common::TableSet set;
                    set.tiles.push_back(tiles[p1]);
                    set.tiles.push_back(tiles[p2]);
                    set.tiles.push_back(tiles[p3]);
                    if(!(ruleEngine.isValidRun(set) || ruleEngine.isValidGroup(set))){
                        continue;
                    }
                    {
                        std::bitset<128> group_bits;
                        group_bits.set(p1,true);
                        group_bits.set(p2,true);
                        group_bits.set(p3,true);
                        possible_groups.push_back(group_bits);
                    }
                    for(int p4 = p3+1; p4 < tiles.size(); p4++){
                        rummikub::common::TableSet set;
                        set.tiles.push_back(tiles[p1]);
                        set.tiles.push_back(tiles[p2]);
                        set.tiles.push_back(tiles[p3]);
                        set.tiles.push_back(tiles[p4]);
                        if(!(ruleEngine.isValidRun(set) || ruleEngine.isValidGroup(set))){
                            continue;
                        }
                        {
                            std::bitset<128> group_bits;
                            group_bits.set(p1,true);
                            group_bits.set(p2,true);
                            group_bits.set(p3,true);
                            group_bits.set(p4,true);
                            possible_groups.push_back(group_bits);
                        }
                        for(int p5 = p4+1; p5 < tiles.size(); p5++){
                            rummikub::common::TableSet set;
                            set.tiles.push_back(tiles[p1]);
                            set.tiles.push_back(tiles[p2]);
                            set.tiles.push_back(tiles[p3]);
                            set.tiles.push_back(tiles[p4]);
                            set.tiles.push_back(tiles[p5]);
                            if(!(ruleEngine.isValidRun(set) || ruleEngine.isValidGroup(set))){
                                continue;
                            }
                            {
                                std::bitset<128> group_bits;
                                group_bits.set(p1,true);
                                group_bits.set(p2,true);
                                group_bits.set(p3,true);
                                group_bits.set(p4,true);
                                group_bits.set(p5,true);
                                possible_groups.push_back(group_bits);
                            }
                        }
                    }
                }
            }
        }

    }

    // std::cout << "[AI " << playerId << "] " << possible_groups.size() << " possible groups found\n";

    //backtracking
    std::vector<std::bitset<128>> solution;
    bool success = generate_used_groups(possible_groups, tiles_left, solution);
    
    // std::cout << "[AI " << playerId << "] Backtracking " << (success ? "succeeded" : "failed") << "\n";

    if(!success){
        return {};
    }

    //build sets
    std::vector<std::vector<rummikub::common::Tile>> result;
    for(std::bitset<128> group_bits : solution){
        std::vector<rummikub::common::Tile> group;
        for(size_t i = 0; i < tiles.size(); i++){
            if(group_bits.test(i)){
                group.push_back(tiles[i]);
            }
        }
        result.push_back(group);
    }

    return result;
}


bool AIPlayer::collision(const std::vector<rummikub::common::TableSet>& sets, const rummikub::common::TableSet& test_set, int newpos){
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
void AIPlayer::make_board_position_prettier(const TurnSnapshot& currentSnapshot, Move& move){
    // {
    //     std::set<std::string> new_set_ids;
    //     for(const rummikub::common::TableSet& set : move.newSets){
    //         bool found = false;
    //         for(const rummikub::common::TableSet& existing_set : currentSnapshot.tableCopy){
    //             if(existing_set.id == set.id){
    //                 found = true;
    //                 break;
    //             }
    //         }
    //         if(!found){
    //             new_set_ids.insert(set.id);
    //         }
    //     }
    //     std::set<std::string> deleted_set_ids;
    //     for(const rummikub::common::TableSet& existing_set : currentSnapshot.tableCopy){
    //         bool found = false;
    //         for(const rummikub::common::TableSet& set : move.newSets){
    //             if(existing_set.id == set.id){
    //                 found = true;
    //                 break;
    //             }
    //         }
    //         if(!found){
    //             deleted_set_ids.insert(existing_set.id);
    //         }
    //     }

    //     //if new sets are same as a deleted set, reuse position and name
    //     for(rummikub::common::TableSet& set : move.newSets){
    //         if(new_set_ids.contains(set.id)){
    //             for(const rummikub::common::TableSet& existing_set : currentSnapshot.tableCopy){
    //                 if(deleted_set_ids.contains(existing_set.id)){
    //                     if(rummikub::common::has_same_tiles(set, existing_set)){
    //                         set.position = existing_set.position;
    //                         set.id = existing_set.id;
    //                         break;
    //                     }
    //                 }
    //             }
    //         }
    //     }
    // }

    //rename and position same tiled sets in move
    for(rummikub::common::TableSet& set : move.newSets){
        //if(set.id in currentSnapshot.tableCopy)
        bool found = false;
        for(const rummikub::common::TableSet& existing_set : currentSnapshot.tableCopy){
            if(existing_set.id == set.id){
                found = true;
                break;
            }
        }
        if(found) continue;

        //set is not an old set => find same tiled set in currentSnapshot

        for(const rummikub::common::TableSet& existing_set : currentSnapshot.tableCopy){
            if(rummikub::common::has_same_tiles(set, existing_set)){
                set.position = existing_set.position;
                set.id = existing_set.id;
                break;
            }
        }

    }



    const std::vector<rummikub::common::TableSet> &tableCopy = currentSnapshot.tableCopy;
    for(rummikub::common::TableSet& set : move.newSets){
        //only if it's a new set (by id)
        bool found = false;
        for(const rummikub::common::TableSet& existing_set : tableCopy){
            if(existing_set.id == set.id){
                found = true;
                break;
            }
        }
        if(found) continue;


        if(collision(move.newSets, set, set.position) || collision(tableCopy, set, set.position)){
            bool resolved = false;
            for(int x_pos = 0; x_pos < 20; x_pos++){
                for(int y_pos = 0; y_pos < 6; y_pos++){
                    int test_pos = y_pos * POS_MULT + x_pos;
                    if(!collision(move.newSets, set, test_pos) && !collision(tableCopy, set, test_pos)){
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