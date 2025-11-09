#pragma once

#include <string>
#include <vector>
#include <map>
#include <tuple>
#include "playerServerInfo.h"
#include "game.h"
#include "gameState.h"


class PlayerServerInfo;
class Game;
class GameState;

// Attributes: settings, chatMessages, leaderboardEEntries (roundscore) might be wrong

class Lobby{
  private:

    struct RoundScore {
        int roundNumber;
        int points;
    };
    
    struct leaderboardEntry {
        std::string playerId;
        std::string playerName;
        std::vector<RoundScore> roundScore;
        int totalScore;
    };

  public:
    Lobby(std::string lobbyId,  std::string lobbyName,  std::string lobbyPassword, int hostId, std::map<std::string,
      PlayerServerInfo> players, std::tuple<int, int, bool> settings, std::vector<std::string> chatMessages,
      std::vector<leaderboardEntry> leaderboardEntries, enum state, Game* gameInstance,
      GameState* currentGameState); // constructor
    ~Lobby(); // destructor
    
    //Operations
    void addPlayer(int playerId, std::string playerName);
    void removePlayer(int playerId);
    void setReady(int playerId, bool ready);
    void updateSettings(int hostId, std::tuple<int, int, bool> settings);
    void onReadyUp(int hostId);
    void onLeaderboard(int playerId);
    void onPlayers(int playerId);
    void startGame(int hostId);
    void toggleState();
    void updateGameState(int playerId);
    void sendPrivateState(std::string playerId);
  
  private:  
    std::string lobbyId;
    std::string lobbyName;
    std::string lobbyPassword;
    int hostId;
    std::map<std::string, PlayerServerInfo> players;
    std::tuple<int, int, bool> settings;
    std::vector<std::string> chatMessages;
    std::vector<leaderboardEntry> leaderboardEntries;
    enum state;
    Game* gameInstance;
    GameState* currentGameState; 
}
