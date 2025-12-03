#pragma once

#include <vector>
#include <nlohmann/json.hpp>
#include "customTypes.h"
#include "tile.h"
#include "tableSet.h"
/**
* @file gameState.h
* @brief Defines the GameState object that contains information about the current
* state of the game in order to apply the flow of the game. Also contains
* JSON helpers.
*/

namespace rummikub::common {

  /**
  * @struct GameStatePhase
  * @brief Represents the different phases of the game state.
  */
  struct GameState {
    /// @brief Groups/runs on the table
    std::vector<TableSet> table;

    /// @brief Tiles remaining in the pool     
    std::vector<Tile> tilePool;

    /// @brief Current player's turn
    int currentPlayerId = -1;

    /// @brief Timestamp when the timer ends
    std::int64_t timerEnds = 0;

    /// @brief Current turn number
    int turnNumber = 0;

    /// @brief Current round number
    int roundNumber = 0;

    /// @brief Current state of the game
    GameStatePhase state = GameStatePhase::LOBBY;

    /// @brief Default constructor
    GameState() = default;
  };

  /**
  * @brief Converts a GameState object to JSON.
  * @param j JSON object to populate
  * @param gs GameState object to convert
  */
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

  /**
  * @brief Converts a JSON object to a GameState object.
  * @param j JSON object to convert
  * @param gs GameState object to populate
  */
  inline void from_json(const nlohmann::json& j, GameState& gs) {
    if (j.contains("table")) j.at("table").get_to(gs.table);
    if (j.contains("tilePool")) j.at("tilePool").get_to(gs.tilePool);
    j.at("currentPlayerId").get_to(gs.currentPlayerId);
    j.at("timerEnds").get_to(gs.timerEnds);
    j.at("turnNumber").get_to(gs.turnNumber);
    j.at("state").get_to(gs.state);
  }

}