#include "ruleEngine.h"
#include "playerServerInfo.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include <algorithm>
#include <set>
#include <iostream>

/**
* @file ruleEngine.cpp
* @class RuleEngine
* @brief Implementation of the RuleEngine class responsible for validating game rules.
* The RuleEngine class provides methods to validate melds and the game table,
* check for valid runs and groups, compute scores, and apply special tile rules.
* It ensures that the game adheres to the defined rules and manages scoring based on
* the current game mode (e.g., extreme mode).
*/


/**
* @brief Constructor for RuleEngine.
* @param minMeldPoints Minimum points required for a valid meld.
* @param extremeMode Boolean flag indicating if extreme mode rules are applied.
*/
RuleEngine::RuleEngine(int minMeldPoints, bool extremeMode) 
    : minMeldPoints(minMeldPoints), extremeMode(extremeMode) {}

/// @brief Destructor for RuleEngine.
RuleEngine::~RuleEngine() {}

//const std::vector<rummikub::common::TableSet>& proposedSets
/**
* @brief Validates a meld based on the current game state.
* @param players Vector of PlayerServerInfo representing the players.
* @param table Vector of TableSet representing the current game table.
* @param history TurnSnapshot representing the history of turns.
* @param currentPlayerId ID of the current player.
* @return True if the meld is valid, false otherwise.
* Function checks if the proposed meld adheres to game rules, including set validity and minimum points.
*/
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

// 
/**
* @brief Validates the game table based on the current game state.
* @param rack Vector of PlayerServerInfo representing the player's rack.
* @param table Vector of TableSet representing the current game table.
* @param history TurnSnapshot representing the history of turns.
* @param currentPlayerId ID of the current player.
* @return True if the table is valid, false otherwise.
* Validate each set on the table and ensure no illegal tile movements occurred.
*/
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

/**
* @brief Checks if a given TableSet is a valid run.
* @param set TableSet to be validated.
* @return True if the set is a valid run, false otherwise.
* A valid run consists of at least three consecutive tiles of the same color.
*/
bool RuleEngine::isValidRun(const rummikub::common::TableSet& set) const {
    std::vector<rummikub::common::Tile> tiles = set.tiles;

    if (tiles.size() < 3 || tiles.size() > 13) {
        return false;
    }

    std::optional<rummikub::common::TileColor> baseColor;
    for (const auto& tile : tiles) {
        if (!tile.isJoker) {
            baseColor = tile.color;
            break;
        }
    }

    if (!baseColor.has_value()) {
        return false;
    }

    for (const auto& tile : tiles) {
        if (!tile.isJoker && tile.color != *baseColor) {
            return false;
        }
    }

    int startNumber = -1;
    for (std::size_t i = 0; i < tiles.size(); i++) {
        if (!tiles[i].isJoker) {
            startNumber = tiles[i].number - static_cast<int>(i);
            break;
        }
    }

    if (startNumber == -1) {
        return false;
    }

    if (startNumber < 1) {
        return false;
    }

    int endNumber = startNumber + static_cast<int>(tiles.size()) - 1;
    if (endNumber > 13) {
        return false;
    }

    int expected = startNumber;
    for (std::size_t i = 0; i < tiles.size(); i++) {
        if (!tiles[i].isJoker) {
            if (tiles[i].number != expected) {
                return false;
            }
        }
        expected++;
    }

    return true;
}

/**
* @brief Checks if a given TableSet is a valid group.
* @param set TableSet to be validated.
* @return True if the set is a valid group, false otherwise.
* A valid group consists of 3 or 4 tiles of the same number but different colors
*/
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

/**
 * @brief Computes the scores for the current game state.
 * @return True if the scores were successfully computed, false otherwise.
 */
bool RuleEngine::computeScores() {
    // TODO: Implement score computation logic
    // Should it not include table sets of each player?
    //int total = 0;
    //for(const auto& tile : tiles){
    //
    //}
    return true;
}

/**
 * @brief Applies special tile rules based on the current game mode.
*/
void RuleEngine::applySpecialTileRules() {
    // TODO: Implement joker/special tile rules
}

// Private helper methods
/**
* @brief Calculates the points for a given TableSet.
* @param set TableSet for which points are to be calculated.
* @return Points of the given set.
*/
int RuleEngine::calculateSetPoints(const rummikub::common::TableSet& set) const {
/*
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
*/
    //recompute type based on tiles since it's not consistent
    bool is_group = true;
    int number = -1;
    for(const rummikub::common::Tile& tile : set.tiles){
        if(!tile.isJoker){
            if(number == -1){
                number = tile.number;
            }else if(tile.number != number){
                is_group = false;
                break;
            }
        }
    }

    if(is_group){
        //all tiles have same number
        return set.tiles[0].value * set.tiles.size();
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

/**
* @brief Checks for duplicate tiles on the game table.
* @param table Vector of TableSet representing the current game table.
* @return True if no duplicate tiles are found, false otherwise.
* Duplicates are determined by tile ID, excluding jokers.
*/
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

/**
* @brief Compares two tiles for equality based on their ID.
* @param a First tile.
* @param b Second tile.
* @return True if the tiles are equal, false otherwise.
*/
bool RuleEngine::tilesEqual(const rummikub::common::Tile& a, const rummikub::common::Tile& b) const {
    return a.id == b.id;
}