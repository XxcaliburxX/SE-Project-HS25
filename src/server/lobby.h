#pragma once

#include <string>
#include <vector>
#include <map>
#include <tuple>
#include <mutex>
#include <functional>
#include <memory>

#include "server/playerServerInfo.h"
#include "common/message.h"

#include "server/game.h"

// Attributes: settings, chatMessages, leaderboardEEntries (roundscore) might be wrong
// (samuel) adjusted lobby header (not final), need to add description

class Lobby {
public:
    using BroadcasterFn = std::function<void(const rummikub::common::Message& msg, const std::vector<int>& broadcastList)>;

    enum class State {
        WAITING,
        RUNNING,
        FINISHED
    };

    struct leaderboardEntry {
        int playerId;
        std::string playerName;
        std::vector<int> roundScores;
        int totalScore;
    };

    Lobby(std::string  id, std::string  name, std::string  password,
            int hostId);

    ~Lobby();

    void addHostPlayer(const PlayerServerInfo& hostInfo);
    bool addPlayer(const PlayerServerInfo& playerInfo, const std::string& password, std::string& errorTxt);
    bool removePlayer(int playerId);
    bool kickPlayer(int senderId, int targetPlayerId, const std::string& reason, std::string& errorTxt);

    void setReady(int playerId, bool ready);
    void onReadyUp(int senderId);

    void onLeaderBoard(int playerId);
    void broadcastPlayers();

    void startGame(int senderId);
    void updateGameState(int playerId);
    void sendPrivateState(int playerId);

    std::tuple<int, int, bool> getSettings() const {std::lock_guard<std::mutex> lock(lobbyMutex); return settings;};
    void updateSettings(int senderId, std::tuple<int, int, bool> newSettings);
    void broadcastSettings();

    std::string getId() const {return lobbyId;};
    std::string getName() const {return lobbyName;}
    std::string getPassword() const {return lobbyPassword;}
    State getState() const {std::lock_guard<std::mutex> lock(lobbyMutex); return lobbyState;};
    int getHostId() const {std::lock_guard<std::mutex> lock(lobbyMutex); return hostId;}
    std::map<int, PlayerServerInfo> getPlayers() const {std::lock_guard<std::mutex> lock(lobbyMutex); return players;}
    std::vector<int> getPlayerIdsExcept(int excludedId) const;

    void setBroadcaster(BroadcasterFn fn);

    void broadcastServerMessage(const std::string& text) const;
    void broadcastChatMessage(int senderId, const std::string& text) const;

    int getRoundNumber() const {std::lock_guard<std::mutex> lock(lobbyMutex); return roundNumber;}
    void applyRoundResult(int winnerId, const std::vector<PlayerServerInfo>& roundPlayers);
    void setState(State newState) {std::lock_guard<std::mutex> lock(lobbyMutex); lobbyState = newState;}

    bool isMatchActive() const {std::lock_guard<std::mutex> lock(lobbyMutex); return matchActive;}

    Game* getGame() {return game.get();}
    const Game* getGame() const {return game.get();}

    bool hasPlayer(int playerId) const;
    bool playerExit(int playerId, const std::string& reason);


private:
    std::string lobbyId;
    std::string lobbyName;
    std::string lobbyPassword;
    int hostId;

    int roundNumber = 0;
    bool matchActive = false;
    std::map<int, PlayerServerInfo> players;
    std::tuple<int, int, bool> settings {5, 120, false};

    std::vector<leaderboardEntry> leaderboardEntries;

    State lobbyState = State::WAITING;

    BroadcasterFn broadcaster;

    mutable std::mutex lobbyMutex;

    std::unique_ptr<Game> game;

    void setNewPlayerLeaderboardEntry(int playerId, const std::string& playerName);
    void removeLeaderboardEntry(int playerId);
};