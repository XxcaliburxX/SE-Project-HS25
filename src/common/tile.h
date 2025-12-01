#pragma once

#include <iostream>
#include <string>
#include <nlohmann/json.hpp>
#include "customTypes.h"

/* Defines the Tile object that contains information about the tile
 * to be able to apply the game rules. Also contains JSON helpers.
 */

namespace rummikub::common {

  struct Tile {
    std::string id;         // unique tile identifier, e.g. "R1" or "BLU10"
    int number = 0;         // 1 to 13, 0 for special
    TileColor color = TileColor::NONE;
    bool isRack = false;    // check if tile is on rack
    bool isJoker = false;   // check if tile is a joker
    SpecialType specialType = SpecialType::NONE;
    int value = 0;          // number, 30 for joker, 15 for special

    // constructors
    Tile() = default;

    Tile(std::string id0, int number0, TileColor color0, bool isRack0 = false,
      bool isJoker0 = false, SpecialType SpecialType0 = SpecialType::NONE,
      int value0 = 0)
    : id(std::move(id0)), number(number0), color(color0), isRack(isRack0),
      isJoker(isJoker0), specialType(SpecialType0), value(value0) {}
  };

  // TODO: should we send the full tile object or create a database with all
  // TODO: existing tiles and then only pass the id?
  inline void to_json(nlohmann::json& j, const Tile& t) {
    j = nlohmann::json{
      {"id", t.id},
      {"number", t.number},
      {"color", t.color},
      {"isRack", t.isRack},
      {"isJoker", t.isJoker},
      {"specialType", t.specialType},
      {"value", t.value}
    };
  }

  inline void from_json(const nlohmann::json& j, Tile& t) {
    j.at("id").get_to(t.id);
    j.at("number").get_to(t.number);
    j.at("color").get_to(t.color);
    j.at("isRack").get_to(t.isRack);
    j.at("isJoker").get_to(t.isJoker);
    j.at("specialType").get_to(t.specialType);
    j.at("value").get_to(t.value);
  }

  inline bool operator<(Tile const& a, Tile const& b) {
    return a.id < b.id;
  }

  inline bool operator==(Tile const& a, Tile const& b) {
    return a.id == b.id;
  }

}