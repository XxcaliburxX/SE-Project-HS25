#include "common/message.h"
#include "common/playerInfo.h"
#include <iostream>
#include <nlohmann/json.hpp>

using namespace rummikub::common;

// ============================================================================
// ST01 - Message Serialization and Parsing
// ============================================================================

int main() {
  std::cout << "ST 01: Testing basic message serialization and parsing:" << std::endl;

  // create basic message
  PlayerInfo p(42, "Flipi", 14);
  nlohmann::json payload = {{"player", p}};
  Message m("sendPlayerInfo", payload, 42);

  nlohmann::json j = m;

  std::cout << "Serialized message: " << std::endl;

  // serialize message
  std::cout << j.dump(2) << std::endl;

  // parse message
  Message inc = j.get<Message>();

  // convert timestamp
  std::time_t ts = static_cast<std::time_t>(inc.timestamp);
  std::tm* ts_local = std::localtime(&ts);

  // get player payload (assume exists)
  auto playerJ = inc.payload["player"];

  std::cout << "Parsed message: " << std::endl;
  std::cout << "Incoming type = " << inc.type << std::endl;
  std::cout << "Player ID = " << playerJ.value("id", -1) << std::endl;
  std::cout << "Player Username = " << playerJ.value("name", "") << std::endl;
  std::cout << "Player Rack Count = " << playerJ.value("rackCount", 0) << std::endl;
  std::cout << "Sender = " << inc.sender << std::endl;
  std::cout << "Time = " << std::put_time(ts_local, "%Y-%m-%d %H:%M:%S") << std::endl;
}