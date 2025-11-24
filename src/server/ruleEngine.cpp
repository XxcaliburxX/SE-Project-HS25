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

bool RuleEngine::validateMeld(const std::vector<PlayerServerInfo>& players, const std::vector<rummikub::common::TableSet>& proposedSets) const {
    // Checks if all proposed sets are valid
    for (const auto& set : proposedSets) {
        if (!isValidRun(set) && !isValidGroup(set)) {
            std::cerr << "[RuleEngine] Invalid set in meld\n";
            return false;
        }
    }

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

// Validate each set on the table
bool RuleEngine::validateTable(const std::vector<PlayerServerInfo>& players, const std::vector<rummikub::common::TableSet>& table) const { 
    for (size_t i = 0; i < table.size(); ++i) {
        if (!isValidRun(table[i]) && !isValidGroup(table[i])) {
            std::cerr << "[RuleEngine] Invalid set at position " << i << "\n";
            return false;
        }
    }

    // TODO: Check for duplicates?
    // if (!checkNoDuplicateTiles(table)) {
    //    std::cerr << "[RuleEngine] Duplicate tiles found on table\n";
    //    return false;
    // }

    return true;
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


    // Sort by number and check consecutive (handle jokers)
    std::sort(tiles.begin(), tiles.end(), 
        [](const auto& a, const auto& b) { 
            // Put jokers at the end for now, handle them in validation
            if (a.isJoker && !b.isJoker) return false;
            if (!a.isJoker && b.isJoker) return true;
            return a.number < b.number; 
        });

    for(size_t i = 1; i < tiles.size(); ++i) {
        // TODO: Include Joker handling logic
        if (!tiles[i].isJoker && !tiles[i-1].isJoker) {
            if (tiles[i].number != tiles[i-1].number + 1) {
                return false;
            }
        }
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
    // Find first non-joker tile to get the number
    for (const auto& tile : tiles) {
        if (!tile.isJoker) {
            number = tile.number;
            break;
        }
    }
    
    // Number doesn't change --> Joker
    if (number == -1) {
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

// Private helper methods¨
// TODO: Issues with empty sets!
int RuleEngine::calculateSetPoints(const rummikub::common::TableSet& set) const {
    int points = 0;
    std::vector<rummikub::common::Tile> tiles = set.tiles;
    for (const auto& tile : tiles) {
        // Use the value field directly, or number for regular tiles
        if (tile.isJoker || tile.specialType != rummikub::common::SpecialType::NONE) {
            points += tile.value; // jokers have value=30, specials have value=15
        } else {
            points += tile.number; // regular tiles use their number
        }
    }
    return points;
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