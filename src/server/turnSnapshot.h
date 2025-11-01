#pragma once

#include <SFML/Network.hpp>
#include <string>
#include <vector>
#include "common/tableSet.h"
#include "common/tile.h"
#include <map>
#include <stdlib.h>

struct TurnSnapshot {
    std::string snapshotId; 
    long timestamp;
    std::vector<rummikub::common::TableSet> tableCopy;
    std::map<int, std::vector<rummikub::common::Tile>> playerRacksCopy;
    int currentPlayerId; 
    int turnNumber; 
    int roundNumber;

    TurnSnapshot() = default;
    
    TurnSnapshot(const std::string& id, long time,
                 const std::vector<rummikub::common::TableSet>& table,
                 const std::map<int, std::vector<rummikub::common::Tile>>& racks,
                 int currentId, int turnNum, int roundNum)
        : snapshotId(id), timestamp(time), tableCopy(table),
          playerRacksCopy(racks), currentPlayerId(currentId),
          turnNumber(turnNum), roundNumber(roundNum) {}; 
};

inline void to_json(nlohmann::json& j, const TurnSnapshot& ts) {
    j = nlohmann::json{
        {"snapshotId", ts.snapshotId},
        {"timestamp", ts.timestamp},
        {"tableCopy", ts.tableCopy},
        {"playerRacksCopy", ts.playerRacksCopy},
        {"currentPlayerId", ts.currentPlayerId},
        {"turnNumber", ts.turnNumber},
        {"roundNumber", ts.roundNumber}
    };
}