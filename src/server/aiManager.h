#pragma once

#include <SFML/Network.hpp>
#include <vector>
#include <map>
#include "aiPlayer.h"
/** 
* @class aiManager
* @brief This class manages the AI players present in a game.
*/
class AIManager {
    public:
        /**
        * @param registerAIPlayer --> registers a new AI player.
        * @param unregisterAIPlayer --> remove an AI player from the manager.
        * @param takeOver --> denotes which disconnected player is taken over by the AI manager.
        * @param release --> vindicates a physical player and moves the role to AI.
        * @param makeMove --> AI player makes a move.
        */

        AIManager(bool active, std::map<int, AIPlayer*> aiPlayers); // constructor
        ~AIManager(); // destructor

        // Operations
        void registerAIPlayer(int playerId, int difficulty);
        void unregisterAIPlayer(int playerId);
        void takeOver(int playerId);
        void release(int playerId);
        void makeMove(int playerId);

    private:
        /**
        * @param active --> boolean, denotes if AI Manager is active.
        * @param aiPlayers --> maps player ID's to AI players.
        */
        bool active; // is AIManager active
        std::map<int, AIPlayer*> aiPlayers; // key: playerId, value: AIPlayer pointer
};