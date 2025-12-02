#pragma once

#include <string>
#include <map>
#include <functional>
#include <memory>
#include <mutex>

#include "common/message.h"
#include "server/playerServerInfo.h"

class Lobby;

using rummikub::common::Message;

class LobbyManager {
public:
    using BroadcasterFn = std::function<void(const rummikub::common::Message& msg, const std::vector<int>& broadcastList)>;

    LobbyManager(int nextLobbyIdCounter = 0);
    ~LobbyManager();

    void setBroadcaster(BroadcasterFn fn);

    std::string createLobby(int hostPlayerId, const std::string& hostPlayerName,
        const std::string& lobbyName, const std::string& lobbyPassword);

    void closeLobby(const std::string& lobbyId);

    Lobby* getLobby(const std::string& lobbyId);

    void broadcastLobbyList(const std::vector<int>& broadcastList);

    void handlePlayerDisconnect(int playerId);

private:
    std::map<std::string, std::unique_ptr<Lobby>> lobbies;
    int nextLobbyIdCounter;
    mutable std::mutex mutex;
    BroadcasterFn broadcaster;

    std::string createLobbyId();
};