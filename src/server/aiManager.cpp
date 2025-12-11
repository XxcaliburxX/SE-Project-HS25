#include "aiManager.h"
#include "common/tableSet.h"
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
        Move move = it->second->decideMove(snapshot);
        if(move.type == Move::LAY_TILES){
            make_board_position_prettier(move);
        }

        // Apply the move to the game
        if(move.type == Move::END_TURN){
            std::cout << "[AI " << playerId << "] Ending turn.\n";
            game->endTurn(playerId);
        }
        else if(move.type == Move::DRAW_TILE){
            std::cout << "[AI " << playerId << "] Drawing a tile.\n";
            game->resetTable(playerId);
            game->endTurn(playerId);
        }
        else if(move.type == Move::LAY_TILES) {
            std::cout << "[AI " << playerId << "] Laying tiles.\n";
            std::string errorTxt;
            game->applyClientState(playerId, move.newSets, move.rackTiles, errorTxt);
            std::cout << errorTxt << std::endl;
            game->endTurn(playerId);
        }
    }
}

bool collision(const std::vector<rummikub::common::TableSet>& sets, const rummikub::common::TableSet& test_set, int newpos){
    int leftest_setpos = newpos;
    int rightest_setpos = newpos + test_set.size() - 1;

    // 1 gap
    leftest_setpos--;
    rightest_setpos++;

    for(const auto& other_set : sets){
        if(&test_set == &other_set) continue;
        int leftest_other_setpos = other_set.position;
        int rightest_other_setpos = other_set.position + other_set.size() - 1;
        if(!(rightest_setpos < leftest_other_setpos || leftest_setpos > rightest_other_setpos)){
            return true;
        }
    }
    return false;
}

static constexpr int POS_MULT = 100000; // pos encoding
void AIManager::make_board_position_prettier(Move& move){
    for(rummikub::common::TableSet& set : move.newSets){
        if(collision(move.newSets, set, set.position)){
            bool resolved = false;
            for(int x_pos = 0; x_pos < 15; x_pos++){
                for(int y_pos = 0; y_pos < 6; y_pos++){
                    int test_pos = y_pos * POS_MULT + x_pos;
                    if(!collision(move.newSets, set, test_pos)){
                        set.position = test_pos;
                        resolved = true;
                        break;
                    }
                }
                if(resolved) break;
            }
        }
    }
}