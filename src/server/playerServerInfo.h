#pragma once

#include <SFML/Network.hpp>
#include <vector>
#include <map>
#include "common/message.h"
#include "sockpp/tcp_socket.h"
#include "connectionInfo.h"
#include "messageHandler.h"
#include "reconnectManager.h"
#include "message.h"
#include <string>
#include "tableSet.h"
#include "tile.h"

class Tile;

class PlayerServerInfo {
    public:
        PlayerServerInfo(int playerId, std::string playerName, bool isHost, bool isReady, bool isConnected,
                        bool isAI, std::vector<Tile> rack, int totalScore, std::map<int, int> roundScores); // constructor
        ~PlayerServerInfo(); // destructor

        // Operations
        void addTile(const Tile& tile);
        void removeTile(std::string tileId);
        void appendScore(int roundNumber, int points);

    private:
        int playerId;
        std::string playerName;
        bool isHost;
        bool isReady;
        bool isConnected;
        bool isAI;
        std::vector<Tile> rack;
        int totalScore;
        std::map<int, int> roundScores; // key: roundNumber, value: points scored in that round
};