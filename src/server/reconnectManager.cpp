#include "server/reconnectManager.h"
#include "server/lobbyManager.h"
#include "server/lobby.h"
#include "server/game.h"
#include "server/messageHandler.h"
#include "common/message.h"

/**
* @file reconnectManager.cpp
* @brief Implementation of the ReconnectManager class for handling player reconnections.
* This class manages player reconnections by tracking pending reconnects with deadlines
* and lobby associations. It provides methods to register disconnections, apply reconnections,
* and handle missed reconnections.
*/

/// @brief Destructor
ReconnectManager::~ReconnectManager() = default;

/**
* @brief Sets the Broadcaster function
* @param fn The broadcaster function to set
*/
void ReconnectManager::setBroadcaster(BroadcasterFn fn) {
    broadcaster = std::move(fn);
}

/**
* @brief Called when a player disconnects
* @param playerId The ID of the disconnected player
*/
void ReconnectManager::onPlayerDisconnected(int playerId) {
    if (!lobbyManager) return;

    Lobby* lobby = lobbyManager->getLobbyOfPlayer(playerId);

    if (!lobby) {
        if (messageHandler && lobbyManager) {
            lobbyManager->handlePlayerDisconnect(playerId);
        }
        return;
    }

    Lobby::State state = lobby->getState();
    bool inGame = state == Lobby::State::RUNNING;

    auto timeNow = std::chrono::steady_clock::now();

    PendingPlayer p {
        lobby->getId(),
        playerId,
        inGame,
        timeNow + std::chrono::milliseconds(reconnectTimeoutMs)
    };

    {
        std::lock_guard<std::mutex> lock(reconnectMutex);
        pending[playerId] = p;
    }

    lobby->markPlayerConnected(playerId, false);

    if (broadcaster) {
        Message msg;
        msg.type = rummikub::common::MessageType::BROADCASTDISCONNECT;
        msg.payload = nlohmann::json::object();
        msg.payload["lobbyId"]  = lobby->getId();
        msg.payload["playerId"] = playerId;
        msg.payload["timeout"]  = reconnectTimeoutMs / 1000;

        auto ids = lobby->getPlayerIdsExcept(-1);
        broadcaster(msg, ids);
    }

    if (inGame) {
        Game* g = lobby->getGame();
        if (g) {
            g->pauseGame(playerId, reconnectTimeoutMs / 1000);

            if (broadcaster) {
                Message msg;
                msg.type = rummikub::common::MessageType::BROADCASTPAUSEGAME;
                msg.payload = nlohmann::json::object();
                msg.payload["lobbyId"] = lobby->getId();
                msg.payload["disconnectedId"] = playerId;
                msg.payload["timeout"] = reconnectTimeoutMs / 1000;

                auto ids = lobby->getPlayerIdsExcept(-1);
                broadcaster(msg, ids);
            }
        }
    } else {
        lobby->setReconnectWindowOpen(true, reconnectTimeoutMs / 1000);
    }
}

/// @brief Tick function to check for expired reconnect windows
void ReconnectManager::tick() {
    std::vector<PendingPlayer> expired;

    auto timeNow = std::chrono::steady_clock::now();

    {
        std::lock_guard<std::mutex> lock(reconnectMutex);

        for (auto it = pending.begin(); it != pending.end(); ) {
            if (timeNow > it->second.windowExpiresAt) {
                expired.push_back(it->second);
                it = pending.erase(it);
            } else {
                ++it;
            }
        }
    }

    for (const auto& p : expired) {
        handleExpired(p);
    }
}

/**
* @brief Handles expired reconnection windows for a player
* @param p The PendingPlayer whose reconnection window has expired
*/
void ReconnectManager::handleExpired(const PendingPlayer& p) {
    if (!lobbyManager) return;

    Lobby* lobby = lobbyManager->getLobby(p.lobbyId);
    if (!lobby) return;

    lobby->playerExit(p.playerId, "disconnected and did not reconnect");

    if (lobby->getPlayers().empty() || lobby->hasOnlyAI()) {
        lobbyManager->closeLobby(p.lobbyId);
        return;
    }

    if (p.inGame) {
        bool anyPending = false;
        {
            std::lock_guard<std::mutex> lock(reconnectMutex);
            anyPending = !pending.empty();
        }

        if (anyPending) {
            return;
        }

        if (Game* g = lobby->getGame()) {
            g->resumeGame();
        }

        if (broadcaster) {
            Message msg;
            msg.type = rummikub::common::MessageType::BROADCASTRESUMEGAME;
            msg.payload = nlohmann::json::object();
            msg.payload["lobbyId"] = lobby->getId();
            broadcaster(msg, lobby->getPlayerIdsExcept(-1));
        }

        lobby->broadcastPlayers();
    } else {
        lobby->setReconnectWindowOpen(false, 0);
        lobby->broadcastServerMessage("Player " + std::to_string(p.playerId) + " failed to reconnect", -1);
    }
}

/**
* @brief Checks if there is a pending reconnect for a given lobby
* @param lobbyId The ID of the lobby to check
* @return True if there is a pending reconnect for the lobby, false otherwise
*/
bool ReconnectManager::hasPendingLobby(const std::string& lobbyId) {
    std::lock_guard<std::mutex> lock(reconnectMutex);

    for (const auto& [pid, p] : pending) {
        if (p.lobbyId == lobbyId) return true;
    }
    return false;
}

/**
* @brief Clears the pending reconnect for a player
* @param playerId The ID of the player whose pending reconnect should be cleared
*/
void ReconnectManager::clearPending(int playerId) {
    std::lock_guard<std::mutex> lock(reconnectMutex);

    pending.erase(playerId);
}

/**
* @brief Checks if a player can rejoin a lobby
* @param playerId The ID of the player
* @param lobbyId The ID of the lobby
* @return True if the player can rejoin the lobby, false otherwise
*/
bool ReconnectManager::canRejoinPlayer(int playerId, const std::string& lobbyId) {
    std::lock_guard<std::mutex> lock(reconnectMutex);

    auto it = pending.find(playerId);
    if (it == pending.end()) return false;

    auto now = std::chrono::steady_clock::now();
    if (now > it->second.windowExpiresAt) {
        return false;
    }

    return it->second.lobbyId == lobbyId;
}

bool ReconnectManager::applyReconnect(int playerId, const std::string& lobbyId) {
    if (!lobbyManager) return false;

    if (!canRejoinPlayer(playerId, lobbyId)) return false;

    Lobby* lobby = lobbyManager->getLobby(lobbyId);
    if (!lobby) {
        clearPending(playerId);
        return false;
    }

    lobby->markPlayerConnected(playerId, true);
    clearPending(playerId);

    lobby->setReconnectWindowOpen(false, 0);

    const bool inGame = lobby->getState() == Lobby::State::RUNNING;

    if (inGame) {
        if (Game* g = lobby->getGame()) {
            if (pending.empty()) {
                g->resumeGame();

                if (broadcaster) {
                    Message resume;
                    resume.type = rummikub::common::MessageType::BROADCASTRESUMEGAME;
                    resume.payload = nlohmann::json::object();
                    resume.payload["lobbyId"] = lobby->getId();
                    broadcaster(resume, lobby->getPlayerIdsExcept(-1));
                }
            }
        }
    }

    nlohmann::json payload = nlohmann::json::object();
    payload["pId"] = playerId;
    payload["lobbyId"] = lobby->getId();
    payload["lobbyName"] = lobby->getName();
    payload["inGame"] = inGame;
    payload["targetPanel"] = inGame ? "game" : "lobby";


    auto [rounds, timer, extreme] = lobby->getSettings();
    payload["settings"] = {
        {"settingsRound", rounds},
        {"settingsTimer", timer},
        {"settingsExtreme", extreme},
    };

    payload["players"] = nlohmann::json::array(); {
        auto players = lobby->getPlayers();

        for (const auto& [pid, info] : players) {
            payload["players"].push_back({
                {"playerId", info.getPlayerId()},
                {"playerName", info.getPlayerName()},
                {"isHost", info.isHost},
                {"isReady", info.isReady},
                {"isConnected", info.isConnected},
                {"isAI", info.isAI},
                {"avatar", info.getAvatar()},
            });
        }
    }

    if (inGame) {
        if (Game* g = lobby->getGame()) {
            Message gs = g->create_gamestate_message();
            payload["gameState"] = gs.payload["gameState"];

            Message ps = g->create_private_gamestate_message(playerId);
            payload["privateState"] = ps.payload;
        }
    }

    if (broadcaster) {
        Message msg;
        msg.type = rummikub::common::MessageType::SUCCESSFULRECONNECT;
        msg.payload = payload;
        broadcaster(msg, std::vector<int>{playerId});
    }

    lobby->broadcastPlayers();

    return true;
}