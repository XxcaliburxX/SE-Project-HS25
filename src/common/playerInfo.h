#pragma once

#include <string>
#include <nlohmann/json.hpp>

/* Defines the PlayerInfo object that contains information about the player
 * to be able to identify and assign properties to them. Also contains JSON helpers.
 */

namespace rummikub::common {

  struct PlayerInfo {
    int id = -1;              // unique player identifier
    std::string name;         // player username
    int rackCount = 0;        // tiles on player's rack
    bool isConnected = false; // is player connection active
    bool isReady = false;
    bool isHost = false;
    bool isAI = false;

    // constructors
    PlayerInfo() = default;

    PlayerInfo(int id0, std::string name0, int rackCount0 = 0,
      bool isConnected0 = false, bool isReady0 = false, bool isHost0 = false, bool isAI0 = false)
    : id(id0), name(std::move(name0)), rackCount(rackCount0),
      isConnected(isConnected0), isReady(isReady0), isHost(isHost0), isAI(isAI0) {}
  };

  inline void to_json(nlohmann::json &j, const PlayerInfo &p) {
    j = nlohmann::json{
      {"id", p.id},
      {"name", p.name},
      {"rackCount", p.rackCount},
      {"isConnected", p.isConnected},
      {"isReady", p.isReady},
      {"isHost", p.isHost},
      {"isAI", p.isAI},
    };
  }

  inline void from_json(nlohmann::json &j, PlayerInfo &p) {
    j.at("id").get_to(p.id);
    j.at("name").get_to(p.name);
    j.at("rackCount").get_to(p.rackCount);
    j.at("isConnected").get_to(p.isConnected);
    j.at("isReady").get_to(p.isReady);
    j.at("isHost").get_to(p.isHost);
    j.at("isAI").get_to(p.isAI);
  }

}