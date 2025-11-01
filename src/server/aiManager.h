#pragma once

#include <SFML/Network.hpp>
#include <vector>
#include <map>
#include "aiPlayer.h"

class AIManager {
    public:
        AIManager(bool active, std::map<int, AIPlayer*> aiPlayers); // constructor
        ~AIManager(); // destructor

        // Operations
        void registerAIPlayer(int playerId, int difficulty);
        void unregisterAIPlayer(int playerId);
        void takeOver(int playerId);
        void release(int playerId);
        void makeMove(int playerId);

    private:
        bool active; // is AIManager active
        std::map<int, AIPlayer*> aiPlayers; // key: playerId, value: AIPlayer pointer
};