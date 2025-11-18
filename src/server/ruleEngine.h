#pragma once

#include <vector>
#include "common/tableSet.h"
#include "common/tile.h"
#include "playerServerInfo.h"

class TableSet;
class Tile;
class PlayerServerInfo;


class RuleEngine{
    public:
        RuleEngine(int minMeldPoints,bool extremeMode);
        ~RuleEngine(); 

        //Unsure about the arguments including rack
        bool validateMeld(const std::vector<PlayerServerInfo>& rack, const std::vector<TableSet>& proposedSets) const;
        bool validateTable(const std::vector<PlayerServerInfo>& rack, const std::vector<TableSet>& table) const;
        bool isValidRun(const TableSet& set) const;
        bool isValidGroup(const TableSet& set) const;
        bool computeScores();
        void applySpecialTileRules();

    private:
        int minMeldPoints = 30;
        bool extremeMode;
};
