#pragma once

#include <SFML/Network.hpp>
#include <string>
#include <turnSnapshot.h>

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
};