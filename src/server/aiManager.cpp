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
        Move move = it->second->decideMove(snapshot, playerId);

        // Apply the move to the game
        if(move.type == Move::END_TURN){
            std::cout << "[AI " << playerId << "] Ending turn.\n";
            game->endTurn(playerId);
            return;
        }
        else if(move.type == Move::DRAW_TILE){
            std::cout << "[AI " << playerId << "] Drawing a tile.\n";
            game->resetTable(playerId);
            game->endTurn(playerId);
            return;
        }
        else if(move.type == Move::LAY_TILES) {
            std::cout << "[AI " << playerId << "] Laying tiles.\n";
            std::string errorTxt;
            game->applyClientState(playerId, move.newSets, move.rackTiles, errorTxt);
            std::cout << errorTxt << std::endl;
        }
    }
}