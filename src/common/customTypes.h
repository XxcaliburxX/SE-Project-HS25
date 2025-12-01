#pragma once

#include <string>
#include <cstdint>
#include <nlohmann/json.hpp>

/* This header defines all the custom types needed for the normal and extreme
 * version of the game. It defines the namespace to be used and contains
 * several JSON helpers.
 */

namespace rummikub::common {

  enum class TileColor {RED, BLUE, YELLOW, BLACK, NONE};
  enum class TableSetType {GROUP, RUN};
  enum class TableSetEffect {LOCKED, POISONED, NONE};
  enum class SpecialType {SUBJOKER, LOCK, LOOP, GOLD, BOMB, POISON, NONE};
  enum class GameStatePhase {LOBBY, RUNNING, PAUSED, FINISHED};

  inline std::int64_t unixTimestamp() {
    return std::time(nullptr);
  }

  // JSON helpers for string representation
  inline void to_json(nlohmann::json& j, const TileColor& c) {
    switch (c) {
      case TileColor::RED: j = "RED"; break;
      case TileColor::BLUE: j = "BLUE"; break;
      case TileColor::YELLOW: j = "YELLOW"; break;
      case TileColor::BLACK: j = "BLACK"; break;
      default: j = "NONE"; break;
    }
  }

  inline void from_json(const nlohmann::json& j, TileColor& c) {
    auto s = j.get<std::string>();

    if (s == "RED") c = TileColor::RED;
    else if (s == "BLUE") c = TileColor::BLUE;
    else if (s == "YELLOW") c = TileColor::YELLOW;
    else if (s == "BLACK") c = TileColor::BLACK;
    else c = TileColor::NONE;
  }

  inline void to_json(nlohmann::json& j, const TableSetType& t) {
    switch (t) {
      case TableSetType::GROUP: j = "GROUP"; break;
      case TableSetType::RUN: j = "RUN"; break;
    }
  }

  inline void from_json(const nlohmann::json& j, TableSetType& t) {
    auto s = j.get<std::string>();

    if (s == "GROUP") t = TableSetType::GROUP;
    else if (s == "RUN") t = TableSetType::RUN;
  }

  inline void to_json(nlohmann::json& j, const TableSetEffect& t) {
    switch (t) {
      case TableSetEffect::LOCKED: j = "LOCKED"; break;
      case TableSetEffect::POISONED: j = "POISONED"; break;
      default: j = "NONE"; break;
    }
  }

  inline void from_json(const nlohmann::json& j, TableSetEffect& t) {
    auto s = j.get<std::string>();

    if (s == "LOCKED") t = TableSetEffect::LOCKED;
    else if (s == "POISONED") t = TableSetEffect::POISONED;
    else t = TableSetEffect::NONE;
  }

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

  inline void to_json(nlohmann::json& j, const GameStatePhase& t) {
    switch (t) {
    case GameStatePhase::RUNNING: j = "RUNNING"; break;
      case GameStatePhase::PAUSED: j = "PAUSED"; break;
      case GameStatePhase::FINISHED: j = "FINISHED"; break;
      default: j = "LOBBY"; break;
    }
  }

  inline void from_json(const nlohmann::json& j, GameStatePhase& t) {
    auto s = j.get<std::string>();

    if (s == "RUNNING") t = GameStatePhase::RUNNING;
    else if (s == "PAUSED") t = GameStatePhase::PAUSED;
    else if (s == "FINISHED") t = GameStatePhase::FINISHED;
    else t = GameStatePhase::LOBBY;
  }

}