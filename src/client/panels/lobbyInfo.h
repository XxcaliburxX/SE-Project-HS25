#pragma once

#include <string>

/**
* @file lobbyInfo.h
* @brief Header file for the LobbyInfo struct
*/

/**
* @struct LobbyInfo
* @brief Represents information about a game lobby
*/

struct LobbyInfo {
    std::string id;       // "LOB01" (string)
    std::string name;     // "GamerLobby" (string)
    int players;          //  "4" (integer)
    std::string state;    // "WAITING" (string)
};