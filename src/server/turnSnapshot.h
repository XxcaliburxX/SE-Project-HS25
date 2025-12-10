#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include "common/tableSet.h"
#include "common/tile.h"
#include <map>
#include <stdlib.h>

/**
* @file turnSnapshot.h
* @struct TurnSnapshot
* @brief Declaration of the TurnSnapshot struct representing a snapshot of the game state at a specific turn.
* The TurnSnapshot struct captures the state of the game table, player racks, and other relevant information
* at a particular turn, allowing for features such as undoing moves or reviewing game history.
*/

struct TurnSnapshot {
    /// @brief Unique identifier for the snapshot.
    std::string snapshotId; 

    /// @brief Timestamp of when the snapshot was taken.
    long timestamp;

    /// @brief Copy of the game table at the time of the snapshot.
    std::vector<rummikub::common::TableSet> tableCopy;

    /// @brief Copy of the player racks at the time of the snapshot.
    std::map<int, std::vector<rummikub::common::Tile>> playerRacksCopy;

    /// @brief ID of the current player at the time of the snapshot.
    int currentPlayerId; 

    /// @brief Turn number at the time of the snapshot.
    int turnNumber; 

    /// @brief Round number at the time of the snapshot.
    int roundNumber;

    std::unordered_map<int, bool> first_meld_done;
    
    /// @brief Default constructor for TurnSnapshot.
    TurnSnapshot() = default;
    
    /**
    * @brief Parameterized constructor for TurnSnapshot.
    * @param id Unique identifier for the snapshot.
    * @param time Timestamp of when the snapshot was taken.
    * @param table Copy of the game table at the time of the snapshot.
    * @param racks Copy of the player racks at the time of the snapshot.
    * @param currentId ID of the current player at the time of the snapshot.
    * @param turnNum Turn number at the time of the snapshot.
    * @param roundNum Round number at the time of the snapshot.
    */
    TurnSnapshot(const std::string& id, long time,
                 const std::vector<rummikub::common::TableSet>& table,
                 const std::map<int, std::vector<rummikub::common::Tile>>& racks,
                 int currentId, int turnNum, int roundNum,
                 const std::unordered_map<int, bool>& firstMeldDone)
        : snapshotId(id), timestamp(time), tableCopy(table),
          playerRacksCopy(racks), currentPlayerId(currentId),
          turnNumber(turnNum), roundNumber(roundNum), first_meld_done(firstMeldDone) {}; 
};

/**
* @brief Serializes a TurnSnapshot object to JSON.
* @param j JSON object to serialize into.
* @param ts TurnSnapshot object to be serialized.
*/
inline void to_json(nlohmann::json& j, const TurnSnapshot& ts) {
    j = nlohmann::json{
        {"snapshotId", ts.snapshotId},
        {"timestamp", ts.timestamp},
        {"tableCopy", ts.tableCopy},
        {"playerRacksCopy", ts.playerRacksCopy},
        {"currentPlayerId", ts.currentPlayerId},
        {"turnNumber", ts.turnNumber},
        {"roundNumber", ts.roundNumber},
        {"first_meld_done", ts.first_meld_done}
    };
}