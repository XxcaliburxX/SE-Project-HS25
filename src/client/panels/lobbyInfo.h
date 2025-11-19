#pragma once

#include <string>

struct LobbyInfo {
    std::string id;       // "LOB01" (string)
    std::string name;     // "GamerLobby" (string)
    int players;          //  "4" (integer)
    std::string state;    // "WAITING" (string)
};