#include <iostream>
#include <iomanip>
#include <sstream>
#include <nlohmann/json.hpp>

#include "server/lobbyManager.h"
#include "server/lobby.h"

using rummikub::common::Message;

LobbyManager::LobbyManager(int nextLobbyIdCounter)
    : nextLobbyIdCounter(nextLobbyIdCounter) {}

LobbyManager::~LobbyManager() = default;

void LobbyManager::setBroadcaster(BroadcasterFn fn) {
    std::vector<Lobby*> lobbyList;

    {
        std::lock_guard<std::mutex> lock(mutex);

        broadcaster = std::move(fn);

        for (auto& l : lobbies) {
            if (l.second) lobbyList.push_back(l.second.get());
        }
    }


    for (auto& l : lobbyList) {
         l->setBroadcaster(broadcaster);
    }
}

std::string LobbyManager::createLobbyId() {
    std::lock_guard<std::mutex> lock(mutex);
    std::ostringstream os;

    os << "LOB" << std::setfill('0') << std::setw(3) << nextLobbyIdCounter++;
    return os.str();
}

std::string LobbyManager::createLobby(int hostPlayerId, const std::string& hostPlayerName, const std::string& lobbyName, const std::string& lobbyPassword) {
    std::string id = createLobbyId();

    {
        std::lock_guard<std::mutex> lock(mutex);
        lobbies.emplace(id, std::make_unique<Lobby>(id, lobbyName, lobbyPassword, hostPlayerId));
    }

    Lobby* newLobby = nullptr;

    {
        std::lock_guard<std::mutex> lock(mutex);
        auto it = lobbies.find(id);
        if (it != lobbies.end()) newLobby = it->second.get();
    }

    if (!newLobby) {
        std::cerr << "LobbyManager failed to find newly created lobby" << std::endl;
        return id;
    }

    if (broadcaster) {
        newLobby->setBroadcaster(broadcaster);
    }

    PlayerServerInfo hostInfo(hostPlayerId, hostPlayerName, true, false, true, false);

    newLobby->addHostPlayer(hostInfo);

    std::cout << "Added player " << hostInfo.getPlayerId() << " as a host to lobby " << newLobby->getId() << std::endl;

    return id;
}

void LobbyManager::closeLobby(const std::string& lobbyId) {
    std::lock_guard<std::mutex> lock(mutex);

    auto it = lobbies.find(lobbyId);

    if (it == lobbies.end()) return;

    auto players = it->second->getPlayers();

    for (auto& player : players) {
        std::string errorTxt;
        it->second->kickPlayer(it->second->getHostId(), player.first, std::string("Lobby closed by server"), errorTxt);
    }

    lobbies.erase(lobbyId);
}

Lobby* LobbyManager::getLobby(const std::string& lobbyId) {
    std::lock_guard<std::mutex> lock(mutex);

    auto it = lobbies.find(lobbyId);
    if (it == lobbies.end()) return nullptr;

    return it->second.get();
}

void LobbyManager::broadcastLobbyList(const std::vector<int>& broadcastList) {
    Message msg;
    msg.type = rummikub::common::MessageType::LOBBIESDETAILS;
    nlohmann::json payload;

    payload["lobbies"] = nlohmann::json::array();

    {
        std::lock_guard<std::mutex> lock(mutex);

        for (const auto& l : lobbies) {
            std::string stateString;

            auto currState = l.second->getState();

            if (currState == Lobby::State::WAITING) stateString = "WAITING";
            else if (currState == Lobby::State::RUNNING) stateString = "RUNNING";
            else stateString = "FINISHED";

            payload["lobbies"].push_back({
                {"id", l.first},
                {"name", l.second->getName()},
                {"players", static_cast<int>(l.second->getPlayers().size())},
                {"state", stateString}
            });
        }
    }

    msg.payload = payload;

    if (broadcaster && !broadcastList.empty()) broadcaster(msg, broadcastList);
}

void LobbyManager::handlePlayerDisconnect(int playerId) {
    Lobby* lobby = nullptr;
    std::string lobbyId;

    {
        std::lock_guard<std::mutex> lock(mutex);
        for (auto& [id, l] : lobbies) {
            if (l && l->hasPlayer(playerId)) {
                lobby = l.get();
                lobbyId = id;
                break;
            }
        }
    }

    if (!lobby) return;

    bool emptyNow = lobby->playerExit(playerId, "disconnected"); // unified exit
    if (emptyNow) {
        closeLobby(lobbyId);
    }
}