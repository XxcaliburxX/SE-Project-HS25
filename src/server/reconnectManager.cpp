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

ReconnectManager::~ReconnectManager() = default;

void ReconnectManager::setBroadcaster(BroadcasterFn fn) {
    broadcaster = std::move(fn);
}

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

void ReconnectManager::handleExpired(const PendingPlayer& p) {
    if (!lobbyManager) return;

    Lobby* lobby = lobbyManager->getLobby(p.lobbyId);
    if (!lobby) return;

    if (p.inGame) {
        Game* g = lobby->getGame();
        bool shouldEndGame = false;

        if (g) {
            shouldEndGame = g->removePlayer(p.playerId);
        }

        lobby->markPlayerConnected(p.playerId, false);

        if (shouldEndGame) {
            lobby->broadcastServerMessage("Game ended: not enough players after disconnect timeout", -1);
            lobby->setState(Lobby::State::FINISHED);
        } else {
            lobby->broadcastServerMessage("Player " + std::to_string(p.playerId) + " did not reconnect", -1);


            if (g && !g->isPaused()) {
                g->broadcastState_to_all_players();
            }
        }

        if (broadcaster) {
            Message msg;
            msg.type = rummikub::common::MessageType::BROADCASTRESUMEGAME;
            msg.payload["lobbyId"] = lobby->getId();
            broadcaster(msg, lobby->getPlayerIdsExcept(-1));
        }
    } else {
        lobby->playerExit(p.playerId, "disconnected and did not reconnect");

        lobby->setReconnectWindowOpen(false, 0);

        lobby->broadcastServerMessage("Player " + std::to_string(p.playerId) + " failed to reconnect", -1);
    }
}

bool ReconnectManager::hasPendingLobby(const std::string& lobbyId) {
    std::lock_guard<std::mutex> lock(reconnectMutex);

    for (const auto& [pid, p] : pending) {
        if (p.lobbyId == lobbyId) return true;
    }
    return false;
}

void ReconnectManager::clearPending(int playerId) {
    std::lock_guard<std::mutex> lock(reconnectMutex);

    pending.erase(playerId);
}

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