#pragma once

#include <vector>
#include "common/tableSet.h"
#include "common/tile.h"
#include "playerServerInfo.h"
#include "turnSnapshot.h"

// class TableSet;
// class Tile;
class PlayerServerInfo;


class RuleEngine{
    public:
        RuleEngine(int minMeldPoints,bool extremeMode);
        ~RuleEngine(); 

        //Unsure about the arguments including rack
        bool validateMeld(const std::vector<PlayerServerInfo>& players, const std::vector<rummikub::common::TableSet>& table, TurnSnapshot history, int currentPlayerId) const;
        bool validateTable(const std::vector<PlayerServerInfo>& rack, const std::vector<rummikub::common::TableSet>& table, TurnSnapshot history, int currentPlayerId) const;
        bool isValidRun(const rummikub::common::TableSet& set) const;
        bool isValidGroup(const rummikub::common::TableSet& set) const;
        bool computeScores();
        void applySpecialTileRules();

        int getMinMeldPoints() const {return minMeldPoints;}
        int getSetPoints(const rummikub::common::TableSet& set) const {return calculateSetPoints(set);}

    private:
        int minMeldPoints = 30;
        bool extremeMode;


        // TODO: Helpers suited?
        int calculateSetPoints(const rummikub::common::TableSet& set) const;
        bool checkNoDuplicateTiles(const std::vector<rummikub::common::TableSet>& table) const;
        bool tilesEqual(const rummikub::common::Tile& a, const rummikub::common::Tile& b) const;
};
