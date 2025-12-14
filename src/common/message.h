#pragma once

#include <string>
#include <nlohmann/json.hpp>
#include "customTypes.h"

/**
* @file message.h
* @brief Defines the default communication object exchanged between server and client.
* Defines the default communication object exchanged between server and client.
* Every event, action or update is transmitted as a Message object serialized
* into JSON format.
*/

namespace rummikub::common {
  /**
  * @struct Message
  * @brief Represents a communication message exchanged between server and client.
  */
  struct Message {
    /// @brief Unique message type identifier
    std::string type;

    /// @brief Message payload, arbitrary JSON data
    nlohmann::json payload;

    /// @brief Sender player username
    int sender;

    /// @brief Timestamp when the message was created
    std::int64_t timestamp = 0;

    /// @brief Default constructor
    Message() = default;

    /**
    * @brief Parameterized constructor
    * @param type0 Message type identifier
    * @param payload0 Message payload (default: empty JSON object)
    * @param sender0 Sender player username (default: -1)
    */
    Message(std::string type0, nlohmann::json payload0 = {},
      int sender0 = -1)
    : type(std::move(type0)), payload(std::move(payload0)),
      sender(std::move(sender0)), timestamp(unixTimestamp()) {}
  };

  /**
  * @brief Serializes a Message object to JSON.
  * @param j JSON object to populate
  * @param m Message object to serialize
  */
  inline void to_json(nlohmann::json& j, const Message& m) {
    j = nlohmann::json{
      {"type", m.type},
      {"payload", m.payload},
      {"sender", m.sender},
      {"timestamp", m.timestamp}
    };
  }

  /**
  * @brief Deserializes a JSON object to a Message object.
  * @param j JSON object to deserialize
  * @param m Message object to populate
  */
  inline void from_json(const nlohmann::json& j, Message& m) {
    j.at("type").get_to(m.type);
    if (j.contains("payload")) j.at("payload").get_to(m.payload);
    j.at("sender").get_to(m.sender);
    j.at("timestamp").get_to(m.timestamp);
  }

  /// @namespace MessageType
  /// @brief Contains constant string identifiers for different message types.
  /// One may refer to the SDS documentation for details about each message type.
  namespace MessageType {
    inline constexpr char SERVERMESSAGE[] = "SERVERMESSAGE";//debug purpose TODO TODELETE

    inline constexpr char HOSTLOBBYREQUEST[] = "HOSTLOBBYREQUEST";
    inline constexpr char HOSTLOBBYDETAILS[] = "HOSTLOBBYDETAILS";
    inline constexpr char GETLOBBIESREQUEST[] = "GETLOBBIESREQUEST";
    inline constexpr char LOBBIESDETAILS[] = "LOBBIESDETAILS";
    inline constexpr char JOINLOBBYREQUEST[] = "JOINLOBBYREQUEST";
    inline constexpr char JOINLOBBYDETAILS[] = "JOINLOBBYDETAILS";
    inline constexpr char HEARTBEAT[] = "HEARTBEAT";
    inline constexpr char READYSTATUS[] = "READYSTATUS";
    inline constexpr char BROADCASTREADYSTATUS[] = "BROADCASTREADYSTATUS";
    inline constexpr char NOTIFYREADYUP[] = "NOTIFYREADYUP";
    inline constexpr char BROADCASTREADYUP[] = "BROADCASTREADYUP";
    inline constexpr char UPDATESETTINGS[] = "UPDATESETTINGS";
    inline constexpr char BROADCASTSETTINGS[] = "BROADCASTSETTINGS";
    inline constexpr char REMOVEPLAYER[] = "REMOVEPLAYER";
    inline constexpr char GOTKICKED[] = "GOTKICKED";
    inline constexpr char SENDLEAVELOBBY[] = "SENDLEAVELOBBY";
    inline constexpr char GETLEADERBOARD[] = "GETLEADERBOARD";
    inline constexpr char BROADCASTLEADERBOARD[] = "BROADCASTLEADERBOARD";
    inline constexpr char GETPLAYERSREQUEST[] = "GETPLAYERSREQUEST";
    inline constexpr char BROADCASTPLAYERS[] = "BROADCASTPLAYERS";
    inline constexpr char GAMESTART[] = "GAMESTART";
    inline constexpr char BROADCASTGAMESTART[] = "BROADCASTGAMESTART";
    inline constexpr char GETGAMESTATE[] = "GETGAMESTATE";
    inline constexpr char BROADCASTGAMESTATE[] = "BROADCASTGAMESTATE";
    inline constexpr char BROADCASTPRIVATESTATE[] = "BROADCASTPRIVATESTATE";
    inline constexpr char SENDTABLESTATE[] = "SENDTABLESTATE";
    inline constexpr char BROADCASTTABLESTATE[] = "BROADCASTTABLESTATE";
    inline constexpr char ENDTURN[] = "ENDTURN";
    inline constexpr char BROADCASTVALIDATION[] = "BROADCASTVALIDATION";
    inline constexpr char BROADCASTNEWTILE[] = "BROADCASTNEWTILE";
    inline constexpr char BROADCASTNEWTURN[] = "BROADCASTNEWTURN";
    inline constexpr char SENDTIMERENDED[] = "SENDTIMERENDED";
    inline constexpr char SENDTABLERESET[] = "SENDTABLERESET";
    inline constexpr char BROADCASTTABLERESET[] = "BROADCASTTABLERESET";
    inline constexpr char SENDCHATMESSAGE[] = "SENDCHATMESSAGE";
    inline constexpr char BROADCASTCHATMESSAGE[] = "BROADCASTCHATMESSAGE";
    inline constexpr char SENDREACTION[] = "SENDREACTION";
    inline constexpr char BROADCASTREACTION[] = "BROADCASTREACTION";
    inline constexpr char BROADCASTENDROUND[] = "BROADCASTENDROUND";
    inline constexpr char BROADCASTRETURNLOBBY[] = "BROADCASTRETURNLOBBY";
    inline constexpr char BROADCASTENDOFGAME[] = "BROADCASTENDOFGAME";
    inline constexpr char BROADCASTDISCONNECT[] = "BROADCASTDISCONNECT";
    inline constexpr char BROADCASTPAUSEGAME[] = "BROADCASTPAUSEGAME";
    inline constexpr char REJOINLOBBYREQUEST[] = "REJOINLOBBYREQUEST";
    inline constexpr char SUCCESSFULRECONNECT[] = "SUCCESSFULRECONNECT";
    inline constexpr char BROADCASTFAILEDRECONNECT[] = "BROADCASTFAILEDRECONNECT";
    inline constexpr char BROADCASTRESUMEGAME[] = "BROADCASTRESUMEGAME";
    inline constexpr char BROADCASTSHUTDOWN[] = "BROADCASTSHUTDOWN";
    inline constexpr char SENDPLAYERINFO[] = "SENDPLAYERINFO";
    inline constexpr char SERVERDISCONNECTED[] = "SERVERDISCONNECTED";
    inline constexpr char ADDBOTPLAYER[] = "ADDBOTPLAYER";
  }

  // enum MessageType {
  //   HOSTLOBBYREQUEST = 1,
  //   HOSTLOBBYDETAILS = 2,
  //   GETLOBBIESREQUEST = 3,
  //   LOBBIESDETAILS = 4,
  //   JOINLOBBYREQUEST = 5,
  //   JOINLOBBYDETAILS = 6,
  //   HEARTBEAT = 7,
  //   READYSTATUS = 8,
  //   BROADCASTREADYSTATUS = 9,
  //   NOTIFYREADYUP = 10,
  //   BROADCASTREADYUP = 11,
  //   UPDATESETTINGS = 12,
  //   BROADCASTSETTINGS = 13,
  //   REMOVEPLAYER = 14,
  //   GOTKICKED = 15,
  //   SENDLEAVELOBBY = 16,
  //   GETLEADERBOARD = 17,
  //   BROADCASTLEADERBOARD = 18,
  //   GETPLAYERSREQUEST = 19,
  //   BROADCASTPLAYERS = 20,
  //   GAMESTART = 21,
  //   BROADCASTGAMESTART = 22,
  //   GETGAMESTATE = 23,
  //   BROADCASTGAMESTATE = 24,
  //   BROADCASTPRIVATESTATE = 25,
  //   SENDTABLESTATE = 26,
  //   BROADCASTTABLESTATE = 27,
  //   ENDTURN = 28,
  //   BROADCASTVALIDATION = 29,
  //   BROADCASTNEWTILE = 30,
  //   BROADCASTNEWTURN = 31,
  //   SENDTIMERENDED = 32,
  //   SENDTABLERESET = 33,
  //   BROADCASTTABLERESET = 34,
  //   SENDCHATMESSAGE = 35,
  //   BROADCASTCHATMESSAGE = 36,
  //   SENDREACTION = 37,
  //   BROADCASTREACTION = 38,
  //   BROADCASTENDROUND = 39,
  //   BROADCASTRETURNLOBBY = 40,
  //   BROADCASTENDOFGAME = 41,
  //   BROADCASTDISCONNECT = 42,
  //   BROADCASTPAUSEGAME = 43,
  //   REJOINLOBBYREQUEST = 44,
  //   BROADCASTFAILEDRECONNECT = 45,
  //   BROADCASTRESUMEGAME = 46,
  //   BROADCASTSHUTDOWN = 47
  //   SENDPLAYERINFO = 48
  // };

}