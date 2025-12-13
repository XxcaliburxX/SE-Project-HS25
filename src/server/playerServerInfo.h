#pragma once

#include <vector>
#include <map>
#include "sockpp/tcp_socket.h"
#include <string>
#include "common/tableSet.h"
#include "common/tile.h"

/**
* @file playerServerInfo.h
* @class PlayerServerInfo
* @brief Declaration of the PlayerServerInfo class for storing player information on the server.
* This class holds information about a player connected to the server, including their ID,
* name, connection status, and game-related data such as their tile rack and scores.
*/

using rummikub::common::Tile;

class PlayerServerInfo {
    public:
        /**
        * @brief Constructor for PlayerServerInfo.
        * @param playerId The unique ID of the player.
        * @param playerName The name of the player.
        * @param isHost Whether the player is the host of the lobby.
        * @param isReady Whether the player is ready to start the game.
        * @param isConnected Whether the player is currently connected.
        * @param isAI Whether the player is an AI-controlled player.
        * This constructor initializes the player information with the provided parameters.
        */
        PlayerServerInfo(int playerId, std::string playerName, bool isHost = false, bool isReady = false,
                     bool isConnected = true, bool isAI = false)
        : playerId(playerId), playerName(std::move(playerName)), totalScore(0), isHost(isHost),
          isReady(isReady), isConnected(isConnected), isAI(isAI) {}
        
        /// @brief Destructor
        ~PlayerServerInfo() = default;

        // Operations
        /// @brief Adds a tile to the player's rack.
        /// @param tile The tile to add.
        void addTile(const Tile& tile) {
            rack.push_back(tile);
        }

        /// @brief Removes a tile from the player's rack by its ID.
        /// @param tileId The ID of the tile to remove.
        void removeTile(const std::string& tileId) {
            auto it = std::find_if(rack.begin(), rack.end(),
                [&](const Tile& t){return t.id == tileId;});
            if (it != rack.end()) rack.erase(it);
        }

        /// @brief Appends score for a specific round and updates total score.
        /// @param roundNumber The round number.
        /// @param points The points scored in that round.
        void appendScore(int roundNumber, int points) {
            roundScores[roundNumber] = points;
            totalScore += points;
        }

        /// @brief Gets the player's ID.
        /// @return The player's ID.
        int getPlayerId() const {return playerId;}

        /// @brief Gets the player's name.
        /// @return The player's name.
        std::string getPlayerName() const {return playerName;}

        /// @brief Gets the player's total score.
        /// @return The player's total score.
        int getTotalScore() const {return totalScore;}

        void setConnected(bool connected) {isConnected = connected;}

        /// @brief Defines whether player is a host.
        bool isHost;

        /// @brief Defines whether player is ready.
        bool isReady;

        /// @brief Defines whether player is connected.
        bool isConnected;

        /// @brief Defines whether player is an AI.
        bool isAI;

        /// @brief Defines whether player has made their initial meld (>=30 points).
        bool hasMadeInitialMeld = false;

        /// @brief The player's unique ID.
        int playerId;

        /// @brief The player's name.
        std::string playerName;

        /// @brief The player's tile rack.
        std::vector<Tile> rack;

        /// @brief The player's total score.
        int totalScore;

        /// @brief The player's scores per round, a mapping from round number to points scored.
        std::map<int, int> roundScores;

        /// @brief player avatar string and getters/setters
        std::string avatar = "avatar_0_100.png";

        void setAvatar(const std::string& avatar0) { avatar = avatar0; }
        const std::string& getAvatar() const {return avatar;}
};