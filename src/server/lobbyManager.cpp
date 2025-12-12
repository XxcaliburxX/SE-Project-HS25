#include <iostream>
#include <iomanip>
#include <sstream>
#include <nlohmann/json.hpp>

#include "server/lobbyManager.h"
#include "server/lobby.h"
#include "server/serverApp.h"

/**
* @file lobbyManager.cpp
* @class LobbyManager
* @brief Implementation of the LobbyManager class for managing multiple game lobbies
* This source file contains the implementation of the LobbyManager class, which is responsible
* for managing multiple game lobbies, including creation, deletion, and player management.
*/

using rummikub::common::Message;

/**
* @brief Creates a unique lobby ID.
* @return A unique lobby ID as a string.
* This method generates a unique lobby ID using a counter.
*/
LobbyManager::LobbyManager(int nextLobbyIdCounter, ServerApp* serverApp): nextLobbyIdCounter(nextLobbyIdCounter), serverApp(serverApp) {

    }

/// @brief Destructor for the LobbyManager class
LobbyManager::~LobbyManager() = default;

/**
* @brief Sets the broadcaster function for sending messages to players.
* @param fn The broadcaster function to set.
* This method sets the broadcaster function and updates all existing lobbies with it.
*/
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

/**
* @brief Obtains the lobby pointer of where the player belongs
* @param playerId ID of the player in question
* @return Reference to the lobby object
*/
Lobby* LobbyManager::getLobbyOfPlayer(int playerId) {
    Lobby* res = nullptr;

    std::lock_guard<std::mutex> lock(mutex);
    for (auto& [id, l] : lobbies) {
        if (l && l->hasPlayer(playerId)) {
            res = l.get();
            break;
        }
    }
    return res;
}

/**
* @brief Creates a unique lobby ID.
* @return A unique lobby ID as a string.
* This method generates a unique lobby ID using a counter.
*/
std::string LobbyManager::createLobbyId() {
    std::lock_guard<std::mutex> lock(mutex);
    std::ostringstream os;

    os << "LOB" << std::setfill('0') << std::setw(3) << nextLobbyIdCounter++;
    return os.str();
}

/**
* @brief Creates a new lobby.
* @param hostPlayerId The ID of the host player.
* @param hostPlayerName The name of the host player.
* @param lobbyName The name of the lobby.
* @param lobbyPassword The password for the lobby.
* @return The unique ID of the newly created lobby.
* This method creates a new lobby with the specified parameters and adds the host player to it.
*/
std::string LobbyManager::createLobby(int hostPlayerId, const std::string& hostPlayerName, const std::string& lobbyName, const std::string& lobbyPassword, const std::string& avatar) {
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

    hostInfo.setAvatar(avatar);

    newLobby->addHostPlayer(hostInfo);

    std::cout << "Added player " << hostInfo.getPlayerId() << " as a host to lobby " << newLobby->getId() << std::endl;

#ifdef ADDBOTTOLOBBY
    const PlayerServerInfo botInfo(serverApp->getConnectionManager()->get_new_playerid(), "Bot", false, true, false, true);
    std::string s;    
    newLobby->addPlayer(botInfo, newLobby->getPassword(), s);
#endif
    return id;
}

/**
* @brief Closes an existing lobby.
* @param lobbyId The unique ID of the lobby to close.
* This method closes the specified lobby and kicks all players from it.
*/
void LobbyManager::closeLobby(const std::string& lobbyId) {
    std::unique_ptr<Lobby> lobby;

    {
        std::lock_guard<std::mutex> lock(mutex);
        auto it = lobbies.find(lobbyId);
        if (it == lobbies.end()) return;

        lobby = std::move(it->second);
        lobbies.erase(it);
    }

    if (!lobby) return;

    auto players = lobby->getPlayers();

    for (auto& [pid, info] : players) {
        std::string err;
        lobby->kickPlayer(lobby->getHostId(), pid, "Lobby closed by server", err);
    }
}

/**
* @brief Retrieves a lobby by its ID.
* @param lobbyId The unique ID of the lobby to retrieve.
* @return A pointer to the Lobby instance, or nullptr if not found.
* This method looks up and returns the lobby with the specified ID.
*/
Lobby* LobbyManager::getLobby(const std::string& lobbyId) {
    std::lock_guard<std::mutex> lock(mutex);

    auto it = lobbies.find(lobbyId);
    if (it == lobbies.end()) return nullptr;

    return it->second.get();
}

/**
* @brief Broadcasts the list of lobbies to a specified list of players.
* @param broadcastList The list of player IDs to broadcast the lobby list to.
* This method constructs a message containing the details of all lobbies 
* and sends it to the specified players.
*/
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

/** 
* @brief Handles the disconnection of a player.
* @param playerId The ID of the disconnected player.
* This method finds the lobby the player was in, removes them from it,
* and closes the lobby if it becomes empty.
*/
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

    bool emptyNow = lobby->playerExit(playerId, "disconnected");
    if (emptyNow) {
        closeLobby(lobbyId);
    }
}

void LobbyManager::checkAIPlayers(){
    std::lock_guard<std::mutex> lock(mutex);

    for (auto& [id, l] : lobbies) {
        if (l) {
            l->checkAIPlayers();
        }
    }
}