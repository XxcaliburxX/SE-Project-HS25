#pragma once

#include <iostream>
#include <string>
#include <nlohmann/json.hpp>
#include "customTypes.h"

/**
* @file tile.h
* @brief Defines the Tile object that contains information about the tile
* to be able to apply the game rules. Also contains JSON helpers.
*/

namespace rummikub::common {
  /// @struct Tile
  /// @brief Represents a tile in the Rummikub game.
  struct Tile {
    /// @brief Unique tile identifier, e.g. "R1" or "BLU10"
    std::string id;

    /// @brief Tile number (1 to 13), 0 for special tiles
    int number = 0;

    /// @brief Tile color
    TileColor color = TileColor::NONE;

    /// @brief Indicates if the tile is currently on a player's rack
    bool isRack = false;

    /// @brief Indicates if the tile is a joker
    bool isJoker = false;

    /// @brief Type of special tile (NONE, PLUS, MINUS)
    SpecialType specialType = SpecialType::NONE;

    /// @brief Point value of the tile, 30 for joker, 15 for special
    int value = 0; 

    /// @brief Default constructor
    Tile() = default;

    /**
    * @brief Parameterized constructor to initialize a Tile object.
    * @param id0 Unique tile identifier
    * @param number0 Tile number
    * @param color0 Tile color
    * @param isRack0 Indicates if the tile is on a player's rack
    * @param isJoker0 Indicates if the tile is a joker
    * @param SpecialType0 Type of special tile
    * @param value0 Point value of the tile 
    */
    Tile(std::string id0, int number0, TileColor color0 = TileColor::BLACK, bool isRack0 = false,
      bool isJoker0 = false, SpecialType SpecialType0 = SpecialType::NONE,
      int value0 = 0)
    : id(std::move(id0)), number(number0), color(color0), isRack(isRack0),
      isJoker(isJoker0), specialType(SpecialType0), value(value0) {}
  };

  // TODO: should we send the full tile object or create a database with all
  // TODO: existing tiles and then only pass the id?
  /**
  * @brief Converts a Tile object to JSON format.
  * @param j JSON object to store the tile data
  * @param t Tile object to be converted
  */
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

  /**
  * @brief Converts JSON format to a Tile object.
  * @param j JSON object containing the tile data
  * @param t Tile object to be populated
  */
  inline void from_json(const nlohmann::json& j, Tile& t) {
    j.at("id").get_to(t.id);
    j.at("number").get_to(t.number);
    j.at("color").get_to(t.color);
    j.at("isRack").get_to(t.isRack);
    j.at("isJoker").get_to(t.isJoker);
    j.at("specialType").get_to(t.specialType);
    j.at("value").get_to(t.value);
  }

  /**
  * @brief Comparison operator to compare two Tile objects based on their IDs.
  * @param a First Tile object
  * @param b Second Tile object
  * @return True if the ID of the first tile is less than the second, false otherwise
  */
  inline bool operator<(Tile const& a, Tile const& b) {
    return a.id < b.id;
  }

  /**
  * @brief Equality operator to compare two Tile objects based on their IDs.
  * @param a First Tile object
  * @param b Second Tile object
  * @return True if the IDs of both tiles are equal, false otherwise
  */
  inline bool operator==(Tile const& a, Tile const& b) {
    return a.id == b.id;
  }
}