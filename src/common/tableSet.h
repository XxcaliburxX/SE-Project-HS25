#pragma once

#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "customTypes.h"
#include "tile.h"
#include <set>
/**
* @file tableSet.h
* @brief Defines the TableSet object that contains information about the group/run
* to be able to apply the game rules. Also contains JSON helpers.
*/

namespace rummikub::common {
  /**
  * @struct TableSet
  * @brief Represents a group or run of tiles on the table.
  */
  struct TableSet {
    /// @brief Unique group/run identifier
    std::string id;           

    /// @brief List of tiles in the group/run
    std::vector<Tile> tiles;

    /// @brief Position of the leftmost tile on the table
    int position = 0;

    /// @brief Type of the table set (GROUP or RUN)
    TableSetType type = TableSetType::GROUP;

    /// @brief Effect applied to the table set (NONE, JOKER, SWAP)
    TableSetEffect effect = TableSetEffect::NONE;

    /// @brief Default constructor
    TableSet() = default;

    /**
    * @brief Parameterized constructor
    * @param id0 Unique group/run identifier
    * @param tiles0 List of tiles in the group/run
    * @param position0 Position of the leftmost tile on the table
    * @param type0 Type of the table set (GROUP or RUN)
    * @param effect0 Effect applied to the table set (NONE, JOKER, SWAP)
    */
    TableSet(std::string id0, std::vector<Tile> tiles0, int position0,
      TableSetType type0, TableSetEffect effect0)
    : id(std::move(id0)), tiles(std::move(tiles0)), position(position0),
      type(type0), effect(effect0) {}

    /// @brief Returns the number of tiles in the table set
    /// @return Number of tiles
    size_t size() const {return tiles.size();}
  };

  /**
  * @brief Converts a TableSet object to JSON.
  * @param j JSON object to populate
  * @param s TableSet object to convert
  */
  inline void to_json(nlohmann::json& j, const TableSet& s) {
    j = nlohmann::json{
      {"id", s.id},
      {"tiles", s.tiles},
      {"position", s.position},
      {"type", s.type},
      {"effect", s.effect}
    };
  }

  /**
  * @brief Converts a JSON object to a TableSet object.
  * @param j JSON object to convert
  * @param s TableSet object to populate
  */
  inline void from_json(const nlohmann::json& j, TableSet& s) {
    j.at("id").get_to(s.id);
    j.at("tiles").get_to(s.tiles);
    j.at("position").get_to(s.position);
    j.at("type").get_to(s.type);
    j.at("effect").get_to(s.effect);
  }

  /**
  * @brief Checks if two TableSet objects have the same tiles (regardless of order) with the same IDs.
  * @param a First TableSet object
  * @param b Second TableSet object
  * @return True if both TableSet objects have the same tiles, false otherwise
  */
  inline bool has_same_tiles(const TableSet& a, const TableSet& b) {
    if (a.tiles.size() != b.tiles.size()) return false;
    std::set<std::string> a_tile_ids;
    std::set<std::string> b_tile_ids;
    for (const auto& tile : a.tiles) {
      a_tile_ids.insert(tile.id);
    }
    for (const auto& tile : b.tiles) {
      b_tile_ids.insert(tile.id);
    }
    return a_tile_ids == b_tile_ids;
  }

}