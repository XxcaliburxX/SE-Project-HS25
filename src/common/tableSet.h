#pragma once

#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "customTypes.h"
#include "tile.h"
#include <set>

/* Defines the TableSet object that contains information about the group/run
 * to be able to apply the game rules. Also contains JSON helpers.
 */

namespace rummikub::common {

  struct TableSet {
    std::string id;           // unique group/run identifier
    std::vector<Tile> tiles;  // list of tiles in group/run
    int position = 0;         // position of leftmost tile on table
    TableSetType type = TableSetType::GROUP;
    TableSetEffect effect = TableSetEffect::NONE;

    // constructors
    TableSet() = default;

    TableSet(std::string id0, std::vector<Tile> tiles0, int position0,
      TableSetType type0, TableSetEffect effect0)
    : id(std::move(id0)), tiles(std::move(tiles0)), position(position0),
      type(type0), effect(effect0) {}

    size_t size() const {return tiles.size();}
  };

  inline void to_json(nlohmann::json& j, const TableSet& s) {
    j = nlohmann::json{
      {"id", s.id},
      {"tiles", s.tiles},
      {"position", s.position},
      {"type", s.type},
      {"effect", s.effect}
    };
  }

  inline void from_json(const nlohmann::json& j, TableSet& s) {
    j.at("id").get_to(s.id);
    j.at("tiles").get_to(s.tiles);
    j.at("position").get_to(s.position);
    j.at("type").get_to(s.type);
    j.at("effect").get_to(s.effect);
  }

  //checks if two TableSets have the same tiles (regardless of order) with the same IDs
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