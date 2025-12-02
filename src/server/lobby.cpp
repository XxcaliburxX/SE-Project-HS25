#include <algorithm>
#include "server/lobby.h"
#include "common/message.h"
#include <nlohmann/json.hpp>
#include <iostream>

using rummikub::common::Message;

Lobby::Lobby(const std::string& id, const std::string& name, const std::string& password, int hostId): lobbyId(id), lobbyName(name), lobbyPassword(password), hostId(hostId), game(this, std::vector<PlayerServerInfo>{}, nullptr, nullptr) {}

Lobby::~Lobby() = default;

void Lobby::setBroadcaster(BroadcasterFn fn) {
    std::lock_guard<std::mutex> lock(lobbyMutex);
    broadcaster = std::move(fn);
}

void Lobby::addHostPlayer(const PlayerServerInfo& hostInfo) {
    Message msg;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        players.emplace(hostInfo.getPlayerId(), hostInfo);
        std::cout << "Added player " << hostInfo.getPlayerId() << " as host to lobby " << lobbyId << std::endl;

        hostId = hostInfo.getPlayerId();

        msg.type = rummikub::common::MessageType::HOSTLOBBYDETAILS;
        nlohmann::json payload;
        payload["lobbyId"] = lobbyId;
        payload["lobbyName"] = lobbyName;
        payload["playerId"] = hostInfo.getPlayerId();

        payload["settings"] = {
            {"settingsRound", std::get<0>(settings)},
            {"settingsTimer", std::get<1>(settings)},
            {"settingsExtreme", std::get<2>(settings)},
        };

        msg.payload = payload;
    }

    if (broadcaster) {
        broadcaster(msg, std::vector<int>{hostInfo.getPlayerId()});

        broadcastPlayers();
    } else {
        std::cerr << "Lobby: addHostPlayer, broadcaster does not exist!" << std::endl;
    }
}

bool Lobby::addPlayer(const PlayerServerInfo& playerInfo, const std::string& password, std::string& errorTxt) {
    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        if (!lobbyPassword.empty() && lobbyPassword != password) {
            errorTxt = "Lobby: invalid password!";
            return false;
        }

        if (players.contains(playerInfo.getPlayerId())) {
            errorTxt = "Lobby: player already in lobby!";
            return false;
        }

        if (static_cast<int>(players.size()) == 6) {
            errorTxt = "Lobby: already full!";
            return false;
        }

        players.emplace(playerInfo.getPlayerId(), playerInfo);
    }

    Message msg;
    msg.type = rummikub::common::MessageType::JOINLOBBYDETAILS;
    nlohmann::json payload;
    payload["lobbyId"] = lobbyId;
    payload["lobbyName"] = lobbyName;
    nlohmann::json playerDetails = nlohmann::json::array();

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        for (const auto& player : players) {
            const PlayerServerInfo& currInfo = player.second;

            playerDetails.push_back({
            {"playerId", currInfo.getPlayerId()},
            {"playerName", currInfo.getPlayerName()},
            {"isHost", currInfo.isHost},
            {"isReady", currInfo.isReady},
            {"isConnected", currInfo.isConnected},
            {"isAI", currInfo.isAI}
            });
        }
    }

    payload["players"] = playerDetails;

    payload["settings"] = {
        {"settingsRound", std::get<0>(settings)},
        {"settingsTimer", std::get<1>(settings)},
        {"settingsExtreme", std::get<2>(settings)},
    };

    msg.payload = payload;

    if (broadcaster) {
        broadcaster(msg, std::vector<int>{playerInfo.getPlayerId()});

        broadcastPlayers();
    } else {
        std::cerr << "Lobby: addPlayer, broadcaster does not exist!" << std::endl;
    }

    std::cout << "Added player " << playerInfo.getPlayerId() << " as a player to lobby " << lobbyId << std::endl;

    return true;
}

bool Lobby::removePlayer(int playerId) {
    std::vector<int> broadcastList;
    bool isEmpty = false;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        auto it = players.find(playerId);
        if (it == players.end()) return players.empty();

        bool wasHost = it->second.isHost;
        players.erase(it);

        // TODO: not sure if it is actually accessing the object or if we need to
        // work on a copy and assign the copy to it
        if (wasHost && !players.empty()) {
            auto nextPlayer = players.begin();
            nextPlayer->second.isHost = true;
            hostId = nextPlayer->first;
        }

        for (auto& player : players) broadcastList.push_back(player.first);
        isEmpty = players.empty();
    }

    broadcastPlayers();

    if (broadcaster && !broadcastList.empty()) {
        Message msg;
        msg.type = rummikub::common::MessageType::SERVERMESSAGE;
        nlohmann::json payload;
        payload["notification"] = "Player " + std::to_string(playerId) + " left the lobby";

        msg.payload = payload;

        broadcaster(msg, broadcastList);
    }

    return players.empty();
}

bool Lobby::kickPlayer(int senderId, int targetPlayerId, const std::string& reason, std::string& errorTxt) {
    Message msg;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        if (senderId != hostId) {
            errorTxt = "Lobby: only the host can kick players!";
            return false;
        }

        auto it = players.find(targetPlayerId);
        if (it == players.end()) {
            errorTxt = "Lobby: player not in lobby, cannot kick!";
            return false;
        }

        players.erase(it);

        msg.type = rummikub::common::MessageType::GOTKICKED;
        nlohmann::json payload;
        payload["reason"] = reason;
        msg.payload = payload;
    }

    if (broadcaster) broadcaster(msg, std::vector<int>{targetPlayerId});

    broadcastPlayers();

    return true;
}

void Lobby::broadcastPlayers() {
    Message msg;
    msg.type = rummikub::common::MessageType::BROADCASTPLAYERS;
    nlohmann::json payload;
    payload["lobbyId"] = lobbyId;

    nlohmann::json playerDetails = nlohmann::json::array();

    std::vector<int> broadcastList;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        for (const auto& player : players) {
            const PlayerServerInfo& currInfo = player.second;

            playerDetails.push_back({
            {"playerId", currInfo.getPlayerId()},
            {"playerName", currInfo.getPlayerName()},
            {"isHost", currInfo.isHost},
            {"isReady", currInfo.isReady},
            {"isConnected", currInfo.isConnected},
            {"isAI", currInfo.isAI}
            });

            broadcastList.push_back(player.first);
        }
    }

    payload["players"] = playerDetails;

    msg.payload = payload;

    if (broadcaster && !broadcastList.empty()) broadcaster(msg, broadcastList);
}

void Lobby::broadcastSettings() {
    Message msg;
    msg.type = rummikub::common::MessageType::BROADCASTSETTINGS;
    nlohmann::json payload;
    payload["lobbyId"] = lobbyId;

    nlohmann::json playerDetails = nlohmann::json::array();

    std::vector<int> broadcastList;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        for (const auto& player : players) {
            broadcastList.push_back(player.first);
        }
    }

    payload["settings"] = {
        {"settingsRound", std::get<0>(settings)},
        {"settingsTimer", std::get<1>(settings)},
        {"settingsExtreme", std::get<2>(settings)},
    };

    msg.payload = payload;

    if (broadcaster && !broadcastList.empty()) broadcaster(msg, broadcastList);
}

void Lobby::setReady(int playerId, bool ready) {
    {
        std::lock_guard<std::mutex> lock(lobbyMutex);
        auto it = players.find(playerId);
        if (it == players.end()){
            std::cout << "Error player not found for setReady" << std::endl;
            return;
        }
        it->second.isReady = ready;
    }

    Message msg;
    msg.type = rummikub::common::MessageType::BROADCASTREADYSTATUS;
    nlohmann::json payload;

    nlohmann::json playerReadyStatus = nlohmann::json::array();
    std::vector<int> broadcastList;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);
        for (const auto& player : players) {
            playerReadyStatus.push_back({{"playerId", player.first}, {"isReady", player.second.isReady}});
            broadcastList.push_back(player.first);
        }
    }

    payload["players"] = playerReadyStatus;
    msg.payload = payload;

    if (broadcaster){
        if(!broadcastList.empty()){
            broadcaster(msg, broadcastList);
        }else{
            std::cout << "Lobby::setReady - no players to broadcast ready status to!" << std::endl;
        }
    }else{
        std::cout << "Lobby::setReady - broadcaster does not exist!" << std::endl;
    }
}

void Lobby::onReadyUp(int senderId) {
    std::vector<int> broadcastList;
    bool isHost = false;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);
        if (senderId != hostId) return;
        isHost = true;

        for (const auto& player : players) {
            broadcastList.push_back(player.first);
        }
    }

    if (isHost && broadcaster && !broadcastList.empty()) {
        Message msg;
        msg.type = rummikub::common::MessageType::BROADCASTREADYUP;
        nlohmann::json payload;
        payload["lobbyId"] = lobbyId;
        msg.payload = payload;

        broadcaster(msg, broadcastList);
    }

}

void Lobby::onLeaderBoard(int playerId) {
    std::vector<int> broadcastList;
    nlohmann::json leaderboard = nlohmann::json::array(); // DELETE, THIS DUMMY DATA STUFF when releasing

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        // ===================== DUMMY DATA FOR DEBUGGING =====================
        // TODO: REMOVE THIS WHOLE BLOCK BEFORE RELEASE
        if (leaderboardEntries.empty()) {
            std::cout << "Lobby::onLeaderBoard - using DUMMY leaderboard data for debugging" << std::endl;

            // Create 3 fake players with 3 rounds of scores
            leaderboard.push_back({
                {"playerId", 1},
                {"playerName", "Alice"},
                {"roundScores", std::vector<int>{10, 20, 30}},
                {"totalScore", 60}
            });

            leaderboard.push_back({
                {"playerId", 2},
                {"playerName", "Bob"},
                {"roundScores", std::vector<int>{15, 5, 25}},
                {"totalScore", 45}
            });

            leaderboard.push_back({
                {"playerId", 3},
                {"playerName", "Charlie"},
                {"roundScores", std::vector<int>{0, 40, 10}},
                {"totalScore", 50}
            });
        } else {
            // REAL DATA PATH (used once game fills leaderboardEntries)
            for (const auto& entry : leaderboardEntries) {
                leaderboard.push_back({
                    {"playerId", entry.playerId},
                    {"playerName", entry.playerName},
                    {"roundScores", entry.roundScores},
                    {"totalScore", entry.totalScore}
                });
            }
        }
        // ================== END DUMMY DATA FOR DEBUGGING =====================

        // Broadcast to all players currently in this lobby
        for (const auto& player : players) {
            broadcastList.push_back(player.first);
        }
    } // end mutex scope

    if (broadcaster && !broadcastList.empty()) {
        Message msg;
        msg.type = rummikub::common::MessageType::BROADCASTLEADERBOARD;

        nlohmann::json payload;
        payload["leaderboard"] = leaderboard; // may be dummy or real
        msg.payload = payload;

        broadcaster(msg, broadcastList);
    }
}


// TODO: update lobby state to running, initialize game and notify players to switch to gamepanel
void Lobby::startGame(int senderId) {//TODO if everything is implemented
    if (senderId != hostId) return;

    // {//TODO
    //     std::lock_guard<std::mutex> lock(lobbyMutex);
    //     for (const auto& player : players) {
    //         if (!player.second.isReady) {
    //             std::cerr << "Lobby: startGame, not all players are ready!" << std::endl;
    //             return;
    //         }
    //     }
    // }

    
    std::vector<PlayerServerInfo> playerOrders = {};
    //iterate std::map<int, PlayerServerInfo> players;
    
    // TODO e.g. randomize order
    std::lock_guard<std::mutex> lock(lobbyMutex);
    for (const auto& playerPair : players) {
        playerOrders.push_back(playerPair.second);
    }

    game = Game(this, playerOrders, nullptr, nullptr);

    //broadcastGameStart
    for(const auto& playerPair : players) {
        std::vector<int> broadcastList = {playerPair.first};
        Message msg;
        msg.type = rummikub::common::MessageType::BROADCASTGAMESTART;
        msg.payload = nlohmann::json::object();
        msg.payload["gameState"] = "RUNNING";
        
        if(broadcaster){
            broadcaster(msg, broadcastList);
        }
    }
}

// TODO: as above
void Lobby::updateGameState(int playerId) {//This is a bit inefficient since we send the gamestate to only one player, but we create the message from scratch every time
    Message m = game.create_gamestate_message();
    if(broadcaster){
        broadcaster(m, std::vector<int>{playerId});
    }
};

// TODO: as above
void Lobby::sendPrivateState(int playerId) {
    Message m = game.create_private_gamestate_message(playerId);
    if(broadcaster){
        broadcaster(m, std::vector<int>{playerId});
    }
}

void Lobby::updateSettings(int senderId, std::tuple<int, int, bool> newSettings) {
    bool isHost = false;
    {
        std::lock_guard<std::mutex> lock(lobbyMutex);
        if (senderId != hostId) return;
        settings = newSettings;
        isHost = true;
    }

    if (isHost) broadcastSettings();
}