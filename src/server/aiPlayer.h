#pragma once

// #include <SFML/Network.hpp>
#include <string>
#include "server/turnSnapshot.h"
#include "common/tile.h"
#include "common/tableSet.h"

class AIPlayer {
    public:
        AIPlayer(int playerId, int difficulty); // Constructor
        ~AIPlayer(); // Destructor

        // Getters --> needed?
        // int getId() const;
        // const std::string& getName() const;

        // Add AI logic methods here
        void decideMove(TurnSnapshot& currentSnapshot);

    private:
        int playerId;
        int difficulty;

        // Decision helpers
        // TODO: Discuss helpers
        struct Move {
            enum Type { LAY_TILES, DRAW_TILE, END_TURN } type;
            std::vector<rummikub::common::Tile> tilesToLay;
            std::vector<rummikub::common::TableSet> newSets;
        };

        
        Move evaluateBestMove(const TurnSnapshot& snapshot);
        Move tryLayInitialMeld(const TurnSnapshot& snapshot);
        Move tryLayAdditional(const TurnSnapshot& snapshot);
        Move tryRearrange(const TurnSnapshot& snapshot);
        
        // Difficulty-based delays (for realism)
        void simulateThinking();
};