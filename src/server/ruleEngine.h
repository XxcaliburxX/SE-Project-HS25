#pragma once

#include <vector>
#include "common/tableSet.h"
#include "common/tile.h"
#include "playerServerInfo.h"
#include "turnSnapshot.h"

/**
* @file ruleEngine.h
* @class RuleEngine
* @brief Declaration of the RuleEngine class responsible for validating game rules.
* The RuleEngine class provides methods to validate melds and the game table,
* check for valid runs and groups, compute scores, and apply special tile rules.
* It ensures that the game adheres to the defined rules and manages scoring based on
* the current game mode (e.g., extreme mode).
*/


// class TableSet;
// class Tile;
class PlayerServerInfo;


class RuleEngine{
    public:
        /**
        * @brief Constructor for RuleEngine.
        * @param minMeldPoints Minimum points required for a valid meld.
        * @param extremeMode Boolean flag indicating if extreme mode rules are applied.
        */
        RuleEngine(int minMeldPoints,bool extremeMode);

        /// @brief Destructor for RuleEngine.
        ~RuleEngine(); 

        //Unsure about the arguments including rack
        /**
        * @brief Validates a meld based on the current game state.
        * @param players Vector of PlayerServerInfo representing the players.
        * @param table Vector of TableSet representing the current game table.
        * @param history TurnSnapshot representing the history of turns.
        * @param currentPlayerId ID of the current player.
        * @return True if the meld is valid, false otherwise.
        */
        bool validateMeld(const std::vector<PlayerServerInfo>& players, const std::vector<rummikub::common::TableSet>& table, TurnSnapshot history, int currentPlayerId) const;
        
        /**
        * @brief Validates the game table based on the current game state.
        * @param rack Vector of PlayerServerInfo representing the player's rack.
        * @param table Vector of TableSet representing the current game table.
        * @param history TurnSnapshot representing the history of turns.
        * @param currentPlayerId ID of the current player.
        * @return True if the table is valid, false otherwise.
        */
        bool validateTable(const std::vector<PlayerServerInfo>& rack, const std::vector<rummikub::common::TableSet>& table, TurnSnapshot history, int currentPlayerId) const;
        
        /**
        * @brief Checks if a given TableSet is a valid run.
        * @param set TableSet to be validated.
        * @return True if the set is a valid run, false otherwise.
        */
        bool isValidRun(const rummikub::common::TableSet& set) const;

        /**
        * @brief Checks if a given TableSet is a valid group.
        * @param set TableSet to be validated.
        * @return True if the set is a valid group, false otherwise.
        */
        bool isValidGroup(const rummikub::common::TableSet& set) const;

        /**
        * @brief Computes scores for players based on the current game state.
        * @return True if scores were computed successfully, false otherwise.
        */
        bool computeScores();

        /// @brief Applies special tile rules based on the current game mode.
        void applySpecialTileRules();

        /**
        * @brief Gets the minimum meld points required.
        * @return Minimum meld points.
        */
        int getMinMeldPoints() const {return minMeldPoints;}

        /**
        * @brief Calculates the points for a given TableSet.
        * @param set TableSet for which points are to be calculated.
        * @return Points of the given set.
        */
        int getSetPoints(const rummikub::common::TableSet& set) const {return calculateSetPoints(set);}

    private:
        /// @brief Minimum points required for a valid meld.
        int minMeldPoints = 30;

        /// @brief Boolean flag indicating if extreme mode rules are applied.
        bool extremeMode;


        // TODO: Helpers suited?
        /**
        * @brief Calculates the points for a given TableSet.
        * @param set TableSet for which points are to be calculated.
        * @return Points of the given set.
        */
        int calculateSetPoints(const rummikub::common::TableSet& set) const;

        /**
        * @brief Checks for duplicate tiles on the game table.
        * @param table Vector of TableSet representing the current game table.
        * @return True if no duplicate tiles are found, false otherwise.
        */
        bool checkNoDuplicateTiles(const std::vector<rummikub::common::TableSet>& table) const;

        /**
        * @brief Compares two tiles for equality.
        * @param a First tile to compare.
        * @param b Second tile to compare.
        * @return True if the tiles are equal, false otherwise.
        */
        bool tilesEqual(const rummikub::common::Tile& a, const rummikub::common::Tile& b) const;
};
