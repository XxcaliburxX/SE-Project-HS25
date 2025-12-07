#pragma once

#include <string>
#include <nlohmann/json.hpp>
/**
* @file playerInfo.h
* @brief Defines the PlayerInfo object that contains information about the player
* to be able to identify and assign properties to them. Also contains JSON helpers.
*/

namespace rummikub::common {
  /**
  * @struct PlayerInfo
  * @brief Represents information about a player.
  */
  struct PlayerInfo {
    /// @brief Unique player identifier
    int id = -1;

    /// @brief Player username
    std::string name;

    /// @brief Number of tiles on player's rack
    int rackCount = 0;

    /// @brief Flag indicating if the player is connected
    bool isConnected = false; 

    /// @brief Flag indicating if the player is ready
    bool isReady = false;

    /// @brief Flag indicating if the player is the host
    bool isHost = false;

    /// @brief Flag indicating if the player is an AI
    bool isAI = false;

    /// @brief string of the avatar image filename
    std::string avatar;

    /// @brief Default constructor
    PlayerInfo() = default;

    /**
    * @brief Parameterized constructor
    * @param id0 Unique player identifier
    * @param name0 Player username
    * @param rackCount0 Number of tiles on player's rack (default: 0)
    * @param isConnected0 Flag indicating if the player is connected (default: false)
    * @param isReady0 Flag indicating if the player is ready (default: false)
    * @param isHost0 Flag indicating if the player is the host (default: false)
    * @param isAI0 Flag indicating if the player is an AI (default: false
    */
    PlayerInfo(int id0, std::string name0, int rackCount0 = 0,
      bool isConnected0 = false, bool isReady0 = false, bool isHost0 = false, bool isAI0 = false)
    : id(id0), name(std::move(name0)), rackCount(rackCount0),
      isConnected(isConnected0), isReady(isReady0), isHost(isHost0), isAI(isAI0) {}
  };

  /**
  * @brief Converts a PlayerInfo object to JSON.
  * @param j JSON object to populate
  * @param p PlayerInfo object to convert
  * Serialization function for PlayerInfo to JSON.
  */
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

  /**
  * @brief Converts a JSON object to a PlayerInfo object.
  * @param j JSON object to convert
  * @param p PlayerInfo object to populate
  * Deserialization function for PlayerInfo from JSON.
  */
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