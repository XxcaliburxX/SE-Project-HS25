#pragma once

#include <vector>
#include <map>
#include "common/message.h"
#include "sockpp/tcp_socket.h"
#include "connectionInfo.h"
#include "messageHandler.h"
#include "reconnectManager.h"
#include "turnSnapshot.h"
#include "common/message.h"
#include <queue>
#include "common/tableSet.h"
#include "common/tile.h"

#include "server/playerServerInfo.h"
#include "server/ruleEngine.h"

class AIManager;

class Game{
    public:
        Game(std::vector<PlayerServerInfo> playerOrders, int currentPlayerId, AIManager* aiManager);//constructor
        ~Game(); // destructor

        // Operations
        void start();
        void broadcastState();
        void endTurn(int playerId);
        void drawTile(int playerId);
        void handleTimerEnds(int playerId);
        TurnSnapshot snapshot();
        void resetTable(int playerId);
        void computeResults();
        void finishRound();
        void pauseGame();
        void resumeGame();


    private:
        std::vector<PlayerServerInfo> playerOrders; // order of players in the game
        std::vector<Tile> tilePool; // pool of tiles available for drawing
        std::vector<rummikub::common::TableSet> table; // current state of the table
        int currentPlayerId; // id of the current player
        int turnNumber; // current turn number
        int roundNumber; // current round number
        long timerEnds; // timestamp when the current turn's timer ends
        TurnSnapshot history; // history of turns
        RuleEngine* ruleEngine; // pointer to the rule engine
        AIManager* aiManager; // pointer to the AI manager
        long startedAt; // timestamp when the game started
        long endedAt; // timestamp when the game ended
};

