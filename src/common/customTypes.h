#pragma once

#include <string>
#include <cstdint>
#include <nlohmann/json.hpp>

/** 
* @file customTypes.h
* @brief Defines custom types and enumerations used in the Rummikub game.
* This header defines all the custom types needed for the normal and extreme
* version of the game. It defines the namespace to be used and contains
* several JSON helpers.
*/

namespace rummikub::common {
  /// @brief Enumeration for tile colors.
  /// @details Represents the possible colors of tiles in the game.
  enum class TileColor {RED, BLUE, YELLOW, BLACK, NONE};

  /// @brief Enumeration for table set types.
  /// @details Represents the possible types of sets on the game table.
  enum class TableSetType {GROUP, RUN};

  /// @brief Enumeration for table set effects.
  /// @details Represents the possible effects that can be applied to sets on the game table.
  enum class TableSetEffect {LOCKED, POISONED, NONE};

  /// @brief Enumeration for special tile types.
  /// @details Represents the possible special tile types in the game.
  enum class SpecialType {SUBJOKER, LOCK, LOOP, GOLD, BOMB, POISON, NONE};

  /// @brief Enumeration for game state phases.
  /// @details Represents the different phases of the game state.
  enum class GameStatePhase {LOBBY, RUNNING, PAUSED, FINISHED};

  /// @brief Gets the current Unix timestamp.
  /// @return Current Unix timestamp as int64_t.
  inline std::int64_t unixTimestamp() {
    return std::time(nullptr);
  }

  // JSON helpers for string representation
  /// @brief Serializes and deserializes custom types to/from JSON.
  /// @param j JSON object.
  /// @param c Tile color to be serialized.
  inline void to_json(nlohmann::json& j, const TileColor& c) {
    switch (c) {
      case TileColor::RED: j = "RED"; break;
      case TileColor::BLUE: j = "BLUE"; break;
      case TileColor::YELLOW: j = "YELLOW"; break;
      case TileColor::BLACK: j = "BLACK"; break;
      default: j = "NONE"; break;
    }
  }

  /// @brief Deserializes a TileColor from JSON.
  /// @param j JSON object.
  /// @param c Tile color to be deserialized.
  inline void from_json(const nlohmann::json& j, TileColor& c) {
    auto s = j.get<std::string>();

    if (s == "RED") c = TileColor::RED;
    else if (s == "BLUE") c = TileColor::BLUE;
    else if (s == "YELLOW") c = TileColor::YELLOW;
    else if (s == "BLACK") c = TileColor::BLACK;
    else c = TileColor::NONE;
  }

  /// @brief Serializes a TableSetType to JSON.
  /// @param j JSON object.
  /// @param t Table set type to be serialized.
  inline void to_json(nlohmann::json& j, const TableSetType& t) {
    switch (t) {
      case TableSetType::GROUP: j = "GROUP"; break;
      case TableSetType::RUN: j = "RUN"; break;
    }
  }

  /// @brief Deserializes a TableSetType from JSON.
  /// @param j JSON object.
  /// @param t Table set type to be deserialized.
  inline void from_json(const nlohmann::json& j, TableSetType& t) {
    auto s = j.get<std::string>();

    if (s == "GROUP") t = TableSetType::GROUP;
    else if (s == "RUN") t = TableSetType::RUN;
  }

  /// @brief Serializes a TableSetEffect to JSON.
  /// @param j JSON object.
  /// @param t Table set effect to be serialized.
  /// @details Used for special tiles (e.g. LOCKED, POISONED).
  inline void to_json(nlohmann::json& j, const TableSetEffect& t) {
    switch (t) {
      case TableSetEffect::LOCKED: j = "LOCKED"; break;
      case TableSetEffect::POISONED: j = "POISONED"; break;
      default: j = "NONE"; break;
    }
  }

  /// @brief Deserializes a TableSetEffect from JSON.
  /// @param j JSON object.
  /// @param t Table set effect to be deserialized.
  inline void from_json(const nlohmann::json& j, TableSetEffect& t) {
    auto s = j.get<std::string>();

    if (s == "LOCKED") t = TableSetEffect::LOCKED;
    else if (s == "POISONED") t = TableSetEffect::POISONED;
    else t = TableSetEffect::NONE;
  }

  /// @brief Serializes a SpecialType to JSON.
  /// @param j JSON object.
  /// @param t Special tile type to be serialized.
  inline void to_json(nlohmann::json& j, const SpecialType& t) {
    switch (t) {
      case SpecialType::SUBJOKER: j = "SUBJOKER"; break;
      case SpecialType::LOCK: j = "LOCK"; break;
      case SpecialType::LOOP: j = "LOOP"; break;
      case SpecialType::GOLD: j = "GOLD"; break;
      case SpecialType::BOMB: j = "BOMB"; break;
      case SpecialType::POISON: j = "POISON"; break;
      default: j = "NONE"; break;
    }
  }

  /// @brief Deserializes a SpecialType from JSON.
  /// @param j JSON object.
  /// @param t Special tile type to be deserialized.
  /// @details Used for special tiles in the game.
  inline void from_json(const nlohmann::json& j, SpecialType& t) {
    auto s = j.get<std::string>();

    if (s == "SUBJOKER") t = SpecialType::SUBJOKER;
    else if (s == "LOCK") t = SpecialType::LOCK;
    else if (s == "LOOP") t = SpecialType::LOOP;
    else if (s == "GOLD") t = SpecialType::GOLD;
    else if (s == "BOMB") t = SpecialType::BOMB;
    else if (s == "POISON") t = SpecialType::POISON;
    else t = SpecialType::NONE;
  }

  /// @brief Serializes a GameStatePhase to JSON.
  /// @param j JSON object.
  /// @param t Game state phase to be serialized.
  inline void to_json(nlohmann::json& j, const GameStatePhase& t) {
    switch (t) {
    case GameStatePhase::RUNNING: j = "RUNNING"; break;
      case GameStatePhase::PAUSED: j = "PAUSED"; break;
      case GameStatePhase::FINISHED: j = "FINISHED"; break;
      default: j = "LOBBY"; break;
    }
  }

  /// @brief Deserializes a GameStatePhase from JSON.
  /// @param j JSON object.
  /// @param t Game state phase to be deserialized.
  inline void from_json(const nlohmann::json& j, GameStatePhase& t) {
    auto s = j.get<std::string>();

    if (s == "RUNNING") t = GameStatePhase::RUNNING;
    else if (s == "PAUSED") t = GameStatePhase::PAUSED;
    else if (s == "FINISHED") t = GameStatePhase::FINISHED;
    else t = GameStatePhase::LOBBY;
  }

}