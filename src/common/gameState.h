#pragma once

#include <vector>
#include <nlohmann/json.hpp>
#include "customTypes.h"
#include "tile.h"
#include "tableSet.h"

/* Defines the GameState object that contains information about the current
 * state of the game in order to apply the flow of the game. Also contains
 * JSON helpers.
 */

namespace rummikub::common {

  struct GameState {
    std::vector<TableSet> table;      // groups/runs on the table
    std::vector<Tile> tilePool;       // remaining tiles in pool
    int currentPlayerId = -1;         // current player's turn
    std::int64_t timerEnds = 0;       // timestamp when timer ends
    int turnNumber = 0;
    int roundNumber = 0;
    GameStatePhase state = GameStatePhase::LOBBY;

    // constructor
    GameState() = default;
  };

  inline void to_json(nlohmann::json& j, const GameState& gs) {
    j = nlohmann::json{
      {"table", gs.table},
      {"tilePool", gs.tilePool},
      {"currentPlayerId", gs.currentPlayerId},
      {"timerEnds", gs.timerEnds},
      {"turnNumber", gs.turnNumber},
      {"roundNumber", gs.roundNumber},
      {"state", gs.state}
    };
  }

  inline void from_json(const nlohmann::json& j, GameState& gs) {
    if (j.contains("table")) j.at("table").get_to(gs.table);
    if (j.contains("tilePool")) j.at("tilePool").get_to(gs.tilePool);
    j.at("currentPlayerId").get_to(gs.currentPlayerId);
    j.at("timerEnds").get_to(gs.timerEnds);
    j.at("turnNumber").get_to(gs.turnNumber);
    j.at("state").get_to(gs.state);
  }

}