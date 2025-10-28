#pragma once

#include <string>
#include <nlohmann/json.hpp>
#include "customTypes.h"

/* Defines the default communication object exchanged between server and client.
 * Every event, action or update is transmitted as a Message object serialized
 * into JSON format.
 */

namespace rummikub::common {

  struct Message {
    std::string type;             // unique message type identifier
    nlohmann::json payload;       // arbitrary message data
    std::string sender;           // player username
    std::int64_t timestamp = 0;

    // constructors
    Message() = default;

    Message(std::string type0, nlohmann::json payload0 = {},
      std::string sender0 = "")
    : type(std::move(type0)), payload(std::move(payload0)),
      sender(std::move(sender0)), timestamp(unixTimestamp()) {}
  };

  inline void to_json(nlohmann::json& j, const Message& m) {
    j = nlohmann::json{
      {"type", m.type},
      {"payload", m.payload},
      {"sender", m.sender},
      {"timestamp", m.timestamp}
    };
  }

  inline void from_json(const nlohmann::json& j, Message& m) {
    j.at("type").get_to(m.type);
    if (j.contains("payload")) j.at("payload").get_to(m.payload);
    j.at("sender").get_to(m.sender);
    j.at("timestamp").get_to(m.timestamp);
  }

}