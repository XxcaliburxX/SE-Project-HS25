#include "ruleEngine.h"
#include "playerServerInfo.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include <algorithm>
#include <set>
#include <iostream>

RuleEngine::RuleEngine(int minMeldPoints, bool extremeMode) 
    : minMeldPoints(minMeldPoints), extremeMode(extremeMode) {}

RuleEngine::~RuleEngine() {}

//const std::vector<rummikub::common::TableSet>& proposedSets
bool RuleEngine::validateMeld(const std::vector<PlayerServerInfo>& players, const std::vector<rummikub::common::TableSet>& table, TurnSnapshot history, int currentPlayerId) const {
    
    if(!validateTable(players, table, history, currentPlayerId)) return false;
    
    //test if oldsets are untouched
    for(const rummikub::common::TableSet &set_old: history.tableCopy){
        bool found = false;
        for(const rummikub::common::TableSet &set: table){
            if(rummikub::common::has_same_tiles(set, set_old)){
                found = true;
                break;
            }
        }
        if(!found){
            return false;
        }
    }

    // construct proposed sets by comparing current table with history
    std::vector<rummikub::common::TableSet> proposedSets;
    for(const rummikub::common::TableSet &set: table){
        bool is_new_set = true;
        for(const rummikub::common::TableSet &set_old: history.tableCopy){
            if(rummikub::common::has_same_tiles(set, set_old)){
                is_new_set = false;
                break;
            }
        }
        if(is_new_set){
            proposedSets.push_back(set);
        }
    }

    //TODELETE: already done in validateTable
    // Checks if all proposed sets are valid
    // for (const auto& set : proposedSets) {
    //     if (!isValidRun(set) && !isValidGroup(set)) {
    //         std::cerr << "[RuleEngine] Invalid set in meld\n";
    //         return false;
    //     }
    // }
    

    // Checks initial meld points
    int totalPoints = 0;
    for (const auto& set : proposedSets) {
        totalPoints += calculateSetPoints(set);
    }

    if (totalPoints < minMeldPoints) {
        std::cerr << "[RuleEngine] Meld points " << totalPoints << " < required " << minMeldPoints << "\n";
        return false;
    }

    return true;
}

// Validate each set on the table and ensure no illegal tile movements
bool RuleEngine::validateTable(const std::vector<PlayerServerInfo>& players, const std::vector<rummikub::common::TableSet>& table, TurnSnapshot history, int currentPlayerId) const {


    for (size_t i = 0; i < table.size(); ++i) {
        if (!isValidRun(table[i]) && !isValidGroup(table[i])) {
            std::cerr << "[RuleEngine] Invalid set at position " << i << "\n";
            return false;
        }
    }

    std::set<rummikub::common::Tile> old_table_tiles;
    for(const rummikub::common::TableSet &set: history.tableCopy){
        for(const rummikub::common::Tile &tile: set.tiles){
            old_table_tiles.insert(tile);
        }
    }

    std::set<rummikub::common::Tile> new_table_tiles;
    for(const rummikub::common::TableSet &set: table){
        for(const rummikub::common::Tile &tile: set.tiles){
            new_table_tiles.insert(tile);
        }
    }

    int currentPlayerId_turn_index = -1;
    {
    int i=0;
        for(const auto& player: players){
            if(player.playerId == currentPlayerId){
                currentPlayerId_turn_index = i;
                break;
            }
            i++;
        }
    }
    if(currentPlayerId_turn_index == -1){
        std::cout << "currentPlayerId_turn_index not found" << std::endl;
        return false;
    }


    std::set<rummikub::common::Tile> old_player_rack{
        history.playerRacksCopy[currentPlayerId].begin(),
        history.playerRacksCopy[currentPlayerId].end()
    };

    std::set<rummikub::common::Tile> new_player_rack{
        players[currentPlayerId_turn_index].rack.begin(),
        players[currentPlayerId_turn_index].rack.end()
    };

    //player can only use tiles from their rack to the table
    // bool valid = std::includes(new_player_rack.begin(), new_player_rack.end(),
    //                            old_player_rack.begin(), old_player_rack.end());
    bool valid = std::includes(old_player_rack.begin(), old_player_rack.end(),
                                new_player_rack.begin(), new_player_rack.end());
    
    std::set<rummikub::common::Tile> tiles_played;//what player played
    std::set_difference(old_player_rack.begin(), old_player_rack.end(),
                        new_player_rack.begin(), new_player_rack.end(),
                        std::inserter(tiles_played, tiles_played.begin()));

    //old + player == new
    std::set<rummikub::common::Tile> combined_tiles;
    std::set_union(old_table_tiles.begin(), old_table_tiles.end(),
                   tiles_played.begin(), tiles_played.end(),
                   std::inserter(combined_tiles, combined_tiles.begin()));
    


    valid = valid && combined_tiles == new_table_tiles;

    // TODO: Check for duplicates?
    // if (!checkNoDuplicateTiles(table)) {
    //    std::cerr << "[RuleEngine] Duplicate tiles found on table\n";
    //    return false;
    // }

    return valid;
}

bool RuleEngine::isValidRun(const rummikub::common::TableSet& set) const {
    // Assuming rummikub::common::TableSet has tiles() method
    std::vector<rummikub::common::Tile> tiles = set.tiles;
    
    if (tiles.size() < 3 || tiles.size() > 13) {
        return false;
    }

    // All tiles must be same color (assuming color is stored as member variable)
    rummikub::common::TileColor color = tiles[0].color;
    for(const auto& tile : tiles) {
        if (tile.color != color || tile.isJoker) {
            // Skip jokers in color check, handle them separately
            if (!tile.isJoker) {
                if (tile.color != color) {
                    return false;
                }
            }
        }
    }


    // // Sort by number and check consecutive (handle jokers)
    // std::sort(tiles.begin(), tiles.end(), 
    //     [](const auto& a, const auto& b) { 
    //         // Put jokers at the end for now, handle them in validation
    //         if (a.isJoker && !b.isJoker) return false;
    //         if (!a.isJoker && b.isJoker) return true;
    //         return a.number < b.number; 
    //     });

    int expectedNumber = -1;
    for(int i=0;i<tiles.size();i++){
        if(!tiles[i].isJoker){
            expectedNumber = tiles[i].number - i;
            break;
        }
    }

    if(expectedNumber == -1){//all jokers
        return false;
    }

    for(size_t i = 0; i < tiles.size(); ++i) {
        if (!tiles[i].isJoker) {
            if (tiles[i].number != expectedNumber) {
                return false;
            }
        }
        expectedNumber++;
    }

    return true;
}

bool RuleEngine::isValidGroup(const rummikub::common::TableSet& set) const {
    std::vector<rummikub::common::Tile> tiles = set.tiles;
    
    if (tiles.size() < 3 || tiles.size() > 4) {
        return false;
    }

    // All tiles must have same number (excluding jokers)
    int number = -1;
    int num_tiles = 0;
    // Find first non-joker tile to get the number
    for (const auto& tile : tiles) {
        if (!tile.isJoker) {
            number = tile.number;
            num_tiles++;
        }
    }
    
    // Number doesn't change --> only Joker
    if (number == -1) {
        return false;
    }

    
    // At least two non-joker tiles needed to form a valid group.. else we count it as a run
    if(num_tiles <= 1){
        return false;
    }

    for (const auto& tile : tiles) {
        if (!tile.isJoker && tile.number != number) {
            return false;
        }
    }

    // All tiles must have different colors (excluding jokers)
    std::set<rummikub::common::TileColor> colors;
    for (const auto& tile : tiles) {
        if (!tile.isJoker) {
            if (colors.count(tile.color) > 0) {
                return false; // Duplicate color
            }
            colors.insert(tile.color);
        }
    }

    return true;
}

bool RuleEngine::computeScores() {
    // TODO: Implement score computation logic
    // Should it not include table sets of each player?
    //int total = 0;
    //for(const auto& tile : tiles){
    //
    //}
    return true;
}

void RuleEngine::applySpecialTileRules() {
    // TODO: Implement joker/special tile rules
}

// Private helper methods
int RuleEngine::calculateSetPoints(const rummikub::common::TableSet& set) const {

    bool is_group = true;
    int number = -1;
    for(const Tile& tile : set.tiles){
        if(!tile.isJoker){
            if(number == -1){
                number = tile.number;
            }else{
                is_group = false;
                break;
            }
        }
    }

    if(is_group){
        //all tiles have same number
        return number * set.tiles.size();
    }else{//is run
        int first_number = -1;
        for(int i=0;i<set.tiles.size();i++){
            if(!set.tiles[i].isJoker){
                first_number = set.tiles[i].number - i;
                break;
            }
        }
        int n = set.tiles.size();
        return first_number * n + ((n-1)*n)/2;
    }



    // int points = 0;
    // std::vector<rummikub::common::Tile> tiles = set.tiles;
    // for (const auto& tile : tiles) {
    //     // Use the value field directly, or number for regular tiles
    //     if (tile.isJoker || tile.specialType != rummikub::common::SpecialType::NONE) {
    //         points += tile.value; // jokers have value=30, specials have value=15
    //     } else {
    //         points += tile.number; // regular tiles use their number
    //     }
    // }
    // return points;
}

bool RuleEngine::checkNoDuplicateTiles(const std::vector<rummikub::common::TableSet>& table) const {
    std::vector<rummikub::common::Tile> allTiles;
    
    // Collect all tiles from table
    for (const auto& set : table) {
        std::vector<rummikub::common::Tile> setTiles = set.tiles;
        allTiles.insert(allTiles.end(), setTiles.begin(), setTiles.end());
    }
    
    // Check for duplicates (excluding jokers)
    for (size_t i = 0; i < allTiles.size(); ++i) {
        for (size_t j = i + 1; j < allTiles.size(); ++j) {
            if (tilesEqual(allTiles[i], allTiles[j]) && !allTiles[i].isJoker && !allTiles[j].isJoker) {
                return false;
            }
        }
    }
    
    return true;
}

bool RuleEngine::tilesEqual(const rummikub::common::Tile& a, const rummikub::common::Tile& b) const {
    return a.id == b.id;
}