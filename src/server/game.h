#pragma once

#include <vector>
#include <unordered_map>

#include "server/connectionManager.h"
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


class Lobby;

class AIManager;

class Game{
    public:
        Game(Lobby* lobby, std::vector<PlayerServerInfo> playerOrders, AIManager* aiManager, ConnectionManager* connectionManager);//constructor
        ~Game(); // destructor

        // Operations
        void start();
        void endTurn(int playerId);
        void drawTile(int playerId);
        //void handleTimerEnds(int playerId);
        TurnSnapshot snapshot();
        void resetTable(int playerId);
        //void computeResults();
        //void finishRound();

        // need to implement these once reconnect manager logic exists
        void pauseGame();
        void resumeGame();

        Message create_gamestate_message();
        Message create_private_gamestate_message(int playerId);

        bool applyClientState(int senderId, const std::vector<rummikub::common::TableSet>& newTable,
            const std::vector<rummikub::common::Tile>& newRack, std::string& errorTxt);

        bool removePlayer(int playerId);

    private:
        Lobby* lobby;
        ConnectionManager* connectionManager;
    public:
        std::vector<PlayerServerInfo> playerOrders; // order of players in the game
    private:
        std::unordered_map<int, bool> first_meld_done;
        std::vector<Tile> tilePool; // pool of tiles available for drawing
    public:
        std::vector<rummikub::common::TableSet> table; // current state of the table
        int currentPlayerId; // id of the current player
    private:
        int turnNumber; // current turn number
        long timerEnds; // timestamp when the current turn's timer ends
        std::vector<TurnSnapshot> history; // history of turns
        RuleEngine* ruleEngine; // pointer to the rule engine
        AIManager* aiManager; // pointer to the AI manager
        long startedAt; // timestamp when the game started
        long endedAt; // timestamp when the game ended

        void reset_game_to(TurnSnapshot turnsnapshot);
        void advance_to_next_player();

        void broadcastState_to_all_players();
};

