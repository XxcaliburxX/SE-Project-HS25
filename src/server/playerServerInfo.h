#pragma once

#include <vector>
#include <map>
#include "sockpp/tcp_socket.h"
#include <string>
#include "common/tableSet.h"
#include "common/tile.h"

using rummikub::common::Tile;

class PlayerServerInfo {
    public:
        PlayerServerInfo(int playerId, std::string playerName, bool isHost = false, bool isReady = false,
                     bool isConnected = true, bool isAI = false)
        : playerId(playerId), playerName(std::move(playerName)), totalScore(0), isHost(isHost),
          isReady(isReady), isConnected(isConnected), isAI(isAI) {}

        ~PlayerServerInfo() = default;

        // Operations
        void addTile(const Tile& tile) {
            rack.push_back(tile);
        }
        void removeTile(const std::string& tileId) {
            auto it = std::find_if(rack.begin(), rack.end(),
                [&](const Tile& t){return t.id == tileId;});
            if (it != rack.end()) rack.erase(it);
        }

        void appendScore(int roundNumber, int points) {
            roundScores[roundNumber] = points;
            totalScore += points;
        }

        int getPlayerId() const {return playerId;}
        std::string getPlayerName() const {return playerName;}
        int getTotalScore() const {return totalScore;}

        bool isHost;
        bool isReady;
        bool isConnected;
        bool isAI;

    private:
        int playerId;
        std::string playerName;

        std::vector<Tile> rack;
        int totalScore;
        std::map<int, int> roundScores; // key: roundNumber, value: points scored in that round
};