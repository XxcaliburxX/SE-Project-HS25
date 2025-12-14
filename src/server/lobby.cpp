#include <algorithm>
#include "server/lobby.h"
#include "common/message.h"
#include "server/aiManager.h"
#include <nlohmann/json.hpp>
#include <iostream>
#include <random>
#include <utility>

/**
* @file lobby.cpp
* @brief Implements the Lobby class for managing game lobbies
*
* This source file contains the implementation of the Lobby class, which is responsible
* for managing game lobbies, including player management, game state, and communication.
*/

using rummikub::common::Message;

/**
* @brief Constructs a Lobby object
* @param id The unique identifier for the lobby
* @param name The name of the lobby
* @param password The password for the lobby (if any)
* @param hostId The ID of the host player
*
* This constructor initializes the lobby with the provided parameters.
*/
Lobby::Lobby(std::string id, std::string name,
             std::string password, int hostId)
    : lobbyId(std::move(id)), lobbyName(std::move(name)), lobbyPassword(std::move(password)), hostId(hostId), game(nullptr) {
    }

/// @brief Destructor for the Lobby class
Lobby::~Lobby() = default;

/// @brief Sets the broadcaster function for sending messages to players.
/// @param fn The broadcaster function to set.
void Lobby::setBroadcaster(BroadcasterFn fn) {
    std::lock_guard<std::mutex> lock(lobbyMutex);
    broadcaster = std::move(fn);
}

/// @brief Rebuilds the leaderboard according to the current players and settings
void Lobby::rebuildLeaderboard() {
    leaderboardEntries.clear();

    int maxRounds = std::get<0>(settings);
    if (maxRounds <= 0) return;

    for (const auto& [pid, info] : players) {
        leaderboardEntries.push_back(leaderboardEntry{
            pid,
            info.getPlayerName(),
            std::vector<int>(maxRounds, 0),
            0
        });
    }
}


/// @brief Adds the host player to the lobby.
/// @param hostInfo The PlayerServerInfo of the host player.
void Lobby::addHostPlayer(const PlayerServerInfo& hostInfo) {
    Message msg;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        players.emplace(hostInfo.getPlayerId(), hostInfo);
        std::cout << "Added player " << hostInfo.getPlayerId() << " as host to lobby " << lobbyId << std::endl;

        hostId = hostInfo.getPlayerId();

        if (!matchActive && roundNumber == 0) {
            rebuildLeaderboard();
        }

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
/** 
* @brief Adds a player to the lobby.
* @param playerInfo The PlayerServerInfo of the player to add
* @param password The password provided by the player
* @param errorTxt A string to hold any error messages
* @return True if the player was added successfully, false otherwise
* This method checks if the lobby is running, if the password is correct,
* if the player is already in the lobby, and if the lobby is full before adding the player.
*/
bool Lobby::addPlayer(const PlayerServerInfo& playerInfo, const std::string& password, std::string& errorTxt) {
    {
        std::cout << "Lobby: adding player " << playerInfo.getPlayerName() << " to lobby " << lobbyId << std::endl;
        std::lock_guard<std::mutex> lock(lobbyMutex);

        if (lobbyState == State::RUNNING) {
            errorTxt = "Game already running: wait until round has finished";
            return false;
        }

        if (!lobbyPassword.empty() && lobbyPassword != password) {
            errorTxt = "Invalid password!";
            return false;
        }

        if (players.contains(playerInfo.getPlayerId())) {
            errorTxt = "Player already in lobby!";
            return false;
        }

        if (static_cast<int>(players.size()) == 6) {
            errorTxt = "Already full!";
            return false;
        }

        if (roundNumber > 0 && matchActive) {
            setNewPlayerLeaderboardEntry(playerInfo.getPlayerId(), playerInfo.getPlayerName());
        }

        players.emplace(playerInfo.getPlayerId(), playerInfo);

        if (!matchActive && roundNumber == 0) {
            rebuildLeaderboard();
        }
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
            {"isAI", currInfo.isAI},
            {"avatar", currInfo.getAvatar()}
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
        onLeaderBoard(playerInfo.getPlayerId());
    } else {
        std::cerr << "Lobby: addPlayer, broadcaster does not exist!" << std::endl;
    }

    std::cout << "Added player " << playerInfo.getPlayerId() << " as a player to lobby " << lobbyId << std::endl;

    return true;
}
/**
* @brief Sets a new leaderboard entry for a player.
* @param playerId The ID of the player
* @param playerName The name of the player
*
* This method checks if the player already has a leaderboard entry. If not, it creates a new entry.
*/
void Lobby::setNewPlayerLeaderboardEntry(int playerId, const std::string& playerName) {
    for (auto& e : leaderboardEntries) {
        if (e.playerId == playerId) return;
    }

    int maxRounds = std::get<0>(settings);
    if (maxRounds < 0) maxRounds = 0;

    if (leaderboardEntries.empty()) {
        leaderboardEntries.push_back(leaderboardEntry{
            playerId,
            playerName,
            std::vector<int>(maxRounds, 0),
            0
        });
        return;
    }

    // assign to worst score
    const leaderboardEntry* worst = &leaderboardEntries[0];

    for (const auto& e : leaderboardEntries) {
        if (e.totalScore < worst->totalScore) worst = &e;
    }

    leaderboardEntry newEntry = *worst;
    newEntry.playerId   = playerId;
    newEntry.playerName = playerName;

    if (static_cast<int>(newEntry.roundScores.size()) < maxRounds) {
        newEntry.roundScores.resize(maxRounds, 0);
    } else if (static_cast<int>(newEntry.roundScores.size()) > maxRounds) {
        newEntry.roundScores.resize(maxRounds);
    }

    leaderboardEntries.push_back(std::move(newEntry));
}

/**
* @brief Removes a player from the lobby.
* @param playerId The ID of the player to remove.
* @return True if the lobby is empty after removal, false otherwise
*
* This method removes the player from the lobby and broadcasts the updated player list.
*/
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

/**
* @brief Kicks a player from the lobby.
* @param senderId The ID of the player sending the kick request.
* @param targetPlayerId The ID of the player to be kicked.
* @param reason The reason for kicking the player.
* @param errorTxt A string to hold any error messages.
* @return True if the player was kicked successfully, false otherwise.
*
* This method checks if the sender is the host, if the target player is in the lobby,
* and then removes the target player from the lobby, sending them a kick message.
*/
bool Lobby::kickPlayer(int senderId, int targetPlayerId, const std::string& reason, std::string& errorTxt) {
    Message msg;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        if (senderId != hostId) {
            errorTxt = "Only the host can kick players!";
            return false;
        }

        auto it = players.find(targetPlayerId);
        if (it == players.end()) {
            errorTxt = "Player not in lobby, cannot kick!";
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

/**
* @brief Broadcasts the current list of players in the lobby.
* This method constructs a message containing the player details.
*/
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
            {"isAI", currInfo.isAI},
            {"avatar", currInfo.getAvatar()}
            });

            broadcastList.push_back(player.first);
        }
    }

    payload["players"] = playerDetails;

    msg.payload = payload;

    if (broadcaster && !broadcastList.empty()) broadcaster(msg, broadcastList);
}

/// @brief Broadcasts the current lobby settings to all players.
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

/// @brief Sets the ready status of a player.
/// @param playerId The ID of the player.
/// @param ready The ready status to set.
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

/// @brief Handles a player's ready-up request.
/// @param senderId The ID of the player sending the ready-up request.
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

/// @brief Handles a player's request to view the leaderboard.
/// @param playerId The ID of the player requesting the leaderboard.
void Lobby::onLeaderBoard(int playerId) {
    std::vector<int> broadcastList;
    std::vector<leaderboardEntry> localEntries;
    int maxRounds = 0;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);
        if (leaderboardEntries.empty()) return;

        maxRounds = std::get<0>(settings);
        if (maxRounds < 0) maxRounds = 0;

        for (auto& e : leaderboardEntries) {
            if (static_cast<int>(e.roundScores.size()) < maxRounds) {
                e.roundScores.resize(maxRounds, 0);
            } else if (static_cast<int>(e.roundScores.size()) > maxRounds) {
                e.roundScores.resize(maxRounds);
            }
        }

        localEntries = leaderboardEntries;

        for (const auto& player : players) {
            broadcastList.push_back(player.first);
        }
    }

    if (broadcaster && !broadcastList.empty()) {
        Message msg;
        msg.type = rummikub::common::MessageType::BROADCASTLEADERBOARD;
        nlohmann::json payload;
        nlohmann::json leaderboard = nlohmann::json::array();

        for (const auto& entry : leaderboardEntries) {
            leaderboard.push_back({
                {"playerId", entry.playerId},
                {"playerName", entry.playerName},
                {"roundScores", entry.roundScores},
                {"totalScore", entry.totalScore}
            });
        }

        payload["leaderboard"] = leaderboard;
        msg.payload = payload;

        broadcaster(msg, broadcastList);
    }
}

/// @brief Starts the game in the lobby.
/// @param senderId The ID of the player requesting to start the game.
void Lobby::startGame(int senderId) {
    if (reconnectWindowOpen) {
        if (broadcaster) {
            Message msg;
            msg.type = rummikub::common::MessageType::SERVERMESSAGE;
            msg.payload["text"] = "Cannot start while waiting for a player to reconnect";
            broadcaster(msg, std::vector<int>{senderId});
        }
        return;
    }

    if (senderId != hostId) {
        std::cerr << "Lobby: cannot start game, sender " << senderId << " is not host: " << hostId << std::endl;
        return;
    }

    std::vector<PlayerServerInfo> playerOrders;
    std::vector<int> playerIds;
    std::string errorMsg;

    int maxRounds = 0;
    bool resetMatchNow = false;

    // get players
    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        maxRounds = std::get<0>(settings);

        if (lobbyState == State::FINISHED) {

            if (game) game.reset();

            resetMatchNow = true;
            leaderboardEntries.clear();
            roundNumber = 0;
            matchActive = false;
            lobbyState = State::WAITING;

            for (auto& p : players) {
                p.second.isReady = false;
                p.second.rack.clear();
            }

            rebuildLeaderboard();

            errorMsg = "Game reset. Please ready up to start a new game";
            goto end_locked;
        }

        if (lobbyState == State::RUNNING) {
            errorMsg = "Game is already running";
            goto end_locked;
        }

        if (matchActive && roundNumber >= maxRounds) {
            errorMsg = "Cannot play any more rounds";
            goto end_locked;
        }

        if (players.size() < 2) {
            errorMsg = "Cannot start game, need at least 2 players";
            goto end_locked;
        }

        for (const auto& [pid, info] : players) {
            playerOrders.push_back(info);
            playerIds.push_back(pid);

            if (matchActive && roundNumber > 0) {
                setNewPlayerLeaderboardEntry(pid, info.getPlayerName());
            }
        }

        if (!matchActive) matchActive = true;

        roundNumber++;

        // release lock
        end_locked:
        ;
    }

    if (!errorMsg.empty()) {
        broadcastServerMessage(errorMsg, -1);
        if (resetMatchNow) {
            broadcastPlayers();
        }
        return;
    }

    // randomize order
    std::random_device rd;
    std::mt19937 gen(rd());
    std::shuffle(playerOrders.begin(), playerOrders.end(), gen);

    game = std::make_unique<Game>(this, playerOrders, nullptr);
    game->start();

    // send game start, then game state and then private state
    if (broadcaster && !playerIds.empty()) {
        // game start message
        Message startMsg;
        startMsg.type = rummikub::common::MessageType::BROADCASTGAMESTART;
        nlohmann::json payload;
        payload["lobbyId"] = lobbyId;

        nlohmann::json order = nlohmann::json::array();
        for (const auto& psi : playerOrders) {
            order.push_back({
                {"playerId", psi.getPlayerId()},
                {"playerName", psi.getPlayerName()},
                {"avatar", psi.getAvatar()},
            });
        }

        payload["playerOrder"] = order;

        startMsg.payload = payload;
        broadcaster(startMsg, playerIds);

        lobbyState = State::RUNNING;

        // game state message
        Message stateMsg = game->create_gamestate_message();
        broadcaster(stateMsg, playerIds);

        // private state messages
        for (const auto& psi : playerOrders) {
            int pid = psi.getPlayerId();
            Message privateMsg = game->create_private_gamestate_message(pid);
            broadcaster(privateMsg, std::vector<int>{pid});
        }
    }
}

// if parameter < 0: send to all players
/// @brief Updates the game state for players in the lobby.
/// @param playerId The ID of the player to update, or -1 to update all players.
void Lobby::updateGameState(int playerId) {
    if (!broadcaster) return;
    if (!game) return;

    Message msg = game->create_gamestate_message();

    if (playerId >= 0) {
        broadcaster(msg, std::vector<int>{playerId});
        return;
    }

    std::vector<int> broadcastList;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);
        for (const auto& [pid, info] : players) {
            broadcastList.push_back(pid);
        }
    }

    if (!broadcastList.empty()) broadcaster(msg, broadcastList);
}

/// @brief Sends the private game state to a specific player.
/// @param playerId The ID of the player to send the private state to.
void Lobby::sendPrivateState(int playerId) {
    if (!game) return;

    Message m = game->create_private_gamestate_message(playerId);

    if(broadcaster) broadcaster(m, std::vector<int>{playerId});
}

/**
* @brief Processes a player's turn in the game.
* @param playerId The ID of the player taking the turn.
* @param turnData The data representing the player's turn.
* This method checks if the game is active and if it's the player's turn,
* then processes the turn and updates the game state accordingly.
*/
void Lobby::updateSettings(int senderId, std::tuple<int, int, bool> newSettings) {
    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        if (senderId != hostId) return;

        if (!matchActive) {
            settings = newSettings;

            if (roundNumber == 0) {
                rebuildLeaderboard();
            }
        }
    }

    if (matchActive) {
        broadcastServerMessage("Settings are locked, match is in progress", -1);
        return;
    }

    broadcastSettings();
}

/// @brief Broadcasts a server message to all players in the lobby.
/// @param text The message text to broadcast.
void Lobby::broadcastServerMessage(const std::string& text, int playerId) const {
    if (!broadcaster) return;

    std::vector<int> playerIds;

    if (playerId == -1) {
        {
            std::lock_guard<std::mutex> lock(lobbyMutex);

            for (const auto& [pid, _] : players) {
                playerIds.push_back(pid);
            }
        }
    } else {
        playerIds.push_back(playerId);
    }

    if (playerIds.empty()) return;

    Message msg;
    msg.type = rummikub::common::MessageType::SERVERMESSAGE;
    msg.payload = nlohmann::json::object();
    msg.payload["text"] = text;

    broadcaster(msg, playerIds);
}


/// @brief Retrieves the IDs of all players except the specified one.
/// @param excludedId The ID of the player to exclude.
/// @return A vector of player IDs excluding the specified player.
std::vector<int> Lobby::getPlayerIdsExcept(int excludedId) const {
    std::vector<int> ids;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        ids.reserve(players.size());

        for (const auto& [pid, _] : players) {
            if (pid != excludedId) ids.push_back(pid);
        }
    }

    return ids;
}

/// @brief Broadcasts a chat message from a player to all other players in the lobby.
/// @param senderId The ID of the player sending the chat message.
/// @param text The chat message text to broadcast.
void Lobby::broadcastChatMessage(int senderId, const std::string& text) const {
    if (!broadcaster) return;

    auto ids = getPlayerIdsExcept(senderId);
    if (ids.empty()) return;

    std::string senderName;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        auto it = players.find(senderId);
        if (it == players.end()) return;

        senderName = it->second.getPlayerName();
    }

    Message msg;
    msg.type = rummikub::common::MessageType::BROADCASTCHATMESSAGE;
    msg.payload = nlohmann::json::object();
    msg.payload["from"] = senderName;
    msg.payload["text"] = text;

    broadcaster(msg, ids);
}

/// @brief Calculates the total score of tiles in a player's rack.
/// @param p The PlayerServerInfo object representing the player.
/// @return The total score of the tiles in the player's rack.
static int rackScoreSum(const PlayerServerInfo& p) {
    int sum = 0;

    for (const auto& t : p.rack) {
        sum += t.value;
    }

    return sum;
}

/// @brief Applies the results of a round to the lobby's leaderboard.
/// @param winnerId The ID of the player who won the round.
/// @param roundPlayers The list of players who participated in the round.
void Lobby::applyRoundResult(int winnerId, const std::vector<PlayerServerInfo>& roundPlayers) {
    int winnerPoints = 0;
    std::map<int, int> playerPenalty;

    for (const auto& p : roundPlayers) {
        int pid = p.getPlayerId();
        int currSum = rackScoreSum(p);

        if (pid != winnerId) {
            playerPenalty[pid] = currSum;
            winnerPoints += currSum;
        }
    }

    int overallWinnerId = -1;
    std::string overallWinnerName;
    bool isLastRound = false;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        const int currentRoundIndex = (roundNumber > 0) ? (roundNumber - 1) : 0;

        int maxRounds = std::get<0>(settings);
        if (maxRounds < 0) maxRounds = 0;

        auto ensureLeaderboardEntry = [&](int pid, const std::string& name) -> leaderboardEntry& {
            for (auto& e : leaderboardEntries) {
                if (e.playerId == pid) {
                    if (static_cast<int>(e.roundScores.size()) < maxRounds) {
                        e.roundScores.resize(maxRounds, 0);
                    }
                    return e;
                }
            }

            leaderboardEntries.push_back(leaderboardEntry{
                pid,
                name,
                std::vector<int>(maxRounds, 0),
                0
            });

            return leaderboardEntries.back();
        };

        for (const auto& p : roundPlayers) {
            int pid = p.getPlayerId();
            int roundScore = (pid == winnerId) ? winnerPoints : -playerPenalty[pid];

            auto& e = ensureLeaderboardEntry(pid, p.getPlayerName());

            int idx = currentRoundIndex;
            if (idx < 0) idx = 0;
            if (idx >= static_cast<int>(e.roundScores.size())) {
                e.roundScores.resize(idx + 1, 0);
            }

            e.roundScores[idx] = roundScore;
            e.totalScore += roundScore;
        }

        int maxRoundsSetting = std::get<0>(settings);
        isLastRound = matchActive && roundNumber >= maxRoundsSetting;

        if (isLastRound && !leaderboardEntries.empty()) {
            const leaderboardEntry* best = &leaderboardEntries[0];

            for (const auto& e : leaderboardEntries) {
                if (e.totalScore > best->totalScore) {
                    best = &e;
                }
            }

            overallWinnerId = best->playerId;
            overallWinnerName = best->playerName;

            lobbyState = State::FINISHED;
            matchActive = false;
        } else if (matchActive) {
            lobbyState = State::WAITING;
        }
    }

    onLeaderBoard(winnerId);

    if (broadcaster) {
        Message msg;
        msg.type = rummikub::common::MessageType::BROADCASTENDROUND;
        msg.payload = nlohmann::json::object();

        std::string roundWinnerName;
        for (const auto& p : roundPlayers) {
            if (p.getPlayerId() == winnerId) {
                roundWinnerName = p.getPlayerName();
                break;
            }
        }

        msg.payload["lobbyId"]    = lobbyId;
        msg.payload["winnerId"]   = winnerId;
        msg.payload["winnerName"] = roundWinnerName;
        msg.payload["roundNumber"] = roundNumber;

        std::vector<int> ids;

        {
            std::lock_guard<std::mutex> lock(lobbyMutex);
            for (const auto& [pid, _] : players) {
                ids.push_back(pid);
            }
        }

        if (!ids.empty()) {
            broadcaster(msg, ids);
        }
    }

    if (isLastRound && overallWinnerId >= 0) {
        broadcastServerMessage("Game finished! Congratulations to " + overallWinnerName + "!", -1);

        if (broadcaster) {
            Message msg;
            msg.type = rummikub::common::MessageType::BROADCASTENDOFGAME;
            msg.payload = nlohmann::json::object();
            msg.payload["lobbyId"]    = lobbyId;
            msg.payload["winnerId"]   = overallWinnerId;
            msg.payload["winnerName"] = overallWinnerName;

            std::vector<int> ids;
            {
                std::lock_guard<std::mutex> lock(lobbyMutex);
                for (const auto& [pid, _] : players) {
                    ids.push_back(pid);
                }
            }

            if (!ids.empty()) {
                broadcaster(msg, ids);
            }
        }
    }
}

/// @brief Checks if a player is in the lobby.
/// @param playerId The ID of the player to check.
/// @return True if the player is in the lobby, false otherwise.
bool Lobby::hasPlayer(int playerId) const {
    std::lock_guard<std::mutex> lock(lobbyMutex);
    return players.find(playerId) != players.end();
}

/// @brief Removes a player's entry from the leaderboard.
/// @param playerId The ID of the player whose leaderboard entry is to be removed.
void Lobby::removeLeaderboardEntry(int playerId) {
    leaderboardEntries.erase(std::remove_if(leaderboardEntries.begin(), leaderboardEntries.end(),
        [playerId](const leaderboardEntry& e) {return e.playerId == playerId;}), leaderboardEntries.end());
}

/// @brief Handles a player's exit from the lobby.
/// @param playerId The ID of the player exiting the lobby.
/// @param reason The reason for the player's exit.
/// @return True if the lobby is empty after the player's exit, false otherwise.
bool Lobby::playerExit(int playerId, const std::string& reason) {
    std::vector<int> remainingIds;
    std::string disconnectName;

    bool wasHost = false;
    bool wasMidGame = false;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);

        auto it = players.find(playerId);
        if (it == players.end()) return players.empty();

        disconnectName = it->second.getPlayerName();
        wasHost = it->second.isHost;

        players.erase(it);

        if (wasHost && !players.empty()) {
            auto nextPlayer = players.begin();
            nextPlayer->second.isHost = true;
            hostId = nextPlayer->first;
        }

        // does not acquire lock
        removeLeaderboardEntry(playerId);

        for (auto& [pid, _] : players) remainingIds.push_back(pid);

        wasMidGame = lobbyState == State::RUNNING && matchActive && game != nullptr;
    }

    broadcastPlayers();
    onLeaderBoard(playerId);

    if (broadcaster && !remainingIds.empty()) {
        Message m;
        m.type = rummikub::common::MessageType::SERVERMESSAGE;
        m.payload = nlohmann::json::object();
        m.payload["text"] = disconnectName + " " + reason;
        broadcaster(m, remainingIds);
    }

    if (wasMidGame && game) {
        std::cout << "Lobby::playerExit: playerId = " << playerId << "left mid game, remaining players = " << remainingIds.size() << std::endl;

        const bool shouldEndGame = game->removePlayer(playerId);

        if (shouldEndGame) {
            std::cout << "Lobby::playerExit: game needs to end now, only 1 player remaining" << std::endl;

            int winnerId = -1;
            std::string winnerName;

            {
                std::lock_guard<std::mutex> lock(lobbyMutex);
                if (!players.empty()) {
                    winnerId = players.begin()->first;
                    winnerName = players.begin()->second.getPlayerName();
                }

                lobbyState = State::FINISHED;
                matchActive = false;
                game.reset();
            }

            if (broadcaster && winnerId >= 0) {
                Message endRoundMsg;
                endRoundMsg.type = rummikub::common::MessageType::BROADCASTENDROUND;
                endRoundMsg.payload = nlohmann::json::object();
                endRoundMsg.payload["lobbyId"] = lobbyId;
                endRoundMsg.payload["winnerId"] = winnerId;
                endRoundMsg.payload["winnerName"] = winnerName;
                endRoundMsg.payload["roundNumber"] = roundNumber;
                broadcaster(endRoundMsg, {winnerId});

                Message endGameMsg;
                endGameMsg.type = rummikub::common::MessageType::BROADCASTENDOFGAME;
                endGameMsg.payload = nlohmann::json::object();
                endGameMsg.payload["lobbyId"] = lobbyId;
                endGameMsg.payload["winnerId"] = winnerId;
                endGameMsg.payload["winnerName"] = winnerName;
                broadcaster(endGameMsg, {winnerId});
            }

            broadcastPlayers();
            return remainingIds.empty();
        }

        updateGameState(-1);

        for (int pid : remainingIds) {
            sendPrivateState(pid);
        }
    }

    return remainingIds.empty();
}

void Lobby::broadcastValidation(int playerId, bool valid) const {
    if (!broadcaster) return;

    std::vector<int> ids;

    {
        std::lock_guard<std::mutex> lock(lobbyMutex);
        for (const auto& [pid, _] : players) {
            ids.push_back(pid);
        }
    }

    if (ids.empty()) return;

    Message msg;
    msg.type = rummikub::common::MessageType::BROADCASTVALIDATION;
    msg.payload = nlohmann::json::object();
    //msg.payload["lobbyId"]  = lobbyId;
    //msg.payload["playerId"] = playerId;
    msg.payload["isValid"] = valid;

    broadcaster(msg, ids);
}

void Lobby::markPlayerConnected(int playerId, bool connected) {
    std::lock_guard<std::mutex> lock(lobbyMutex);

    auto it = players.find(playerId);

    if (it != players.end()) {
        it->second.setConnected(connected);
    }
}

void Lobby::setReconnectWindowOpen(bool open, int seconds) {
    std::lock_guard<std::mutex> lock(lobbyMutex);

    reconnectWindowOpen   = open;
    reconnectWindowSeconds = open ? seconds : 0;
}

int Lobby::findDisconnectedPlayer(const std::string& username) const {
    std::lock_guard<std::mutex> lock(lobbyMutex);

    for (const auto& [pid, info] : players) {
        if (!info.isConnected && info.getPlayerName() == username) {
            return pid;
        }
    }

    return -1;
}


void Lobby::checkAIPlayers(){
    if(lobbyState != Lobby::State::RUNNING)return;
    if (game) {
        game->checkAIPlayers();
    }
}

void Lobby::tick(){
    if(lobbyState != Lobby::State::RUNNING)return;
    if (game) {
        game->tick();
    }
}

bool Lobby::hasOnlyAI() const {
    std::lock_guard<std::mutex> lock(lobbyMutex);

    if (players.empty()) return true;

    for (const auto& [pid, info] : players) {
        if (!info.isAI) return false;
    }
    return true;
}