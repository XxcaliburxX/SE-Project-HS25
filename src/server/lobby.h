#pragma once

#include <string>
#include <vector>
#include <map>
#include <tuple>

#include <vector>
#include <map>
#include "tableSet.h"
#include "tile.h"

class TableSet;
class Tile;
class PlayerServerInfo;


class Lobby{
    public:
        Lobby(std::string lobbyId,  std::string lobbyName,  std::string lobbyPassword, hostId, players, Game gameInstance,
          GameState currentGameSate);
        ~Lobby(); 

        //Unsure about the arguments
        bool validateMeld(const std::vector<PlayerServerInfo>& rack, const std::vector<TableSet>& proposedSets) const;
        bool validateTable(const std::vector<PlayerServerInfo>& rack, const std::vector<TableSet>& table) const;
        bool isValidRun(const TableSet& set) const;
        bool isValidGroup(const TableSet& set) const;
        bool computeScores();
        void applySpecialTileRules();

    private:
        std::string lobbyId;
        std::string lobbyName;
        std::string lobbyPassword;
        std::string hostId;
        std::map<std::string, PlayerServerInfo> players;


        State initialState
        Game gameInstance;
        GameState currentGameSate;
}
