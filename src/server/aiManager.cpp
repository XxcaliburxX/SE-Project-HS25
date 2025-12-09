#include "aiManager.h"
#include "server/turnSnapshot.h"


AIManager::AIManager(bool active, std::map<int, AIPlayer*> aiPlayers, Game* game){
    this->active = active;
    this->aiPlayers = std::move(aiPlayers);
    this->game = game;
}

AIManager::~AIManager(){
    for (auto& [id, ai] : aiPlayers) {
        delete ai;
    }
}

void AIManager::registerAIPlayer(int playerId, int difficulty){
    if (aiPlayers.find(playerId) != aiPlayers.end()) {
        return; // already registered
    }

    AIPlayer* newAI = new AIPlayer(playerId, difficulty);
    aiPlayers[playerId] = newAI;
}

void AIManager::unregisterAIPlayer(int playerId) {
    auto it = aiPlayers.find(playerId);
    if (it != aiPlayers.end()) {
        delete it->second;
        aiPlayers.erase(it);
    }
}

void AIManager::takeOver(int playerId){
    registerAIPlayer(playerId, 1);
}

void AIManager::release(int playerId){
    unregisterAIPlayer(playerId);
}

void AIManager::makeMove(int playerId){
    auto it = aiPlayers.find(playerId);
    if (it != aiPlayers.end()) {
        TurnSnapshot snapshot = game->snapshot();
        it->second->decideMove(snapshot);
    }
}