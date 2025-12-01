#include "game.h"
#include "common/message.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include "server/messageHandler.h"
#include "server/connectionManager.h"
#include "server/playerServerInfo.h"
#include "server/turnSnapshot.h"
#include "server/lobby.h"

std::vector<rummikub::common::Tile> buildTilePool() {
    std::vector<rummikub::common::Tile> tilePool;
    tilePool.reserve(106);

    using TC = rummikub::common::TileColor;

    auto addTwo = [&](TC color, int number) {
        for (int i = 0; i < 2; i++) {
            rummikub::common::Tile t;
            std::ostringstream os;

            char prefix = 'b';

            switch (color) {
            case TC::BLACK: prefix = 'b'; break;
            case TC::BLUE: prefix = 'u'; break; // u for blue
            case TC::RED: prefix = 'r'; break;
            case TC::YELLOW: prefix = 'y'; break;
            default: prefix = 'x'; break;
            }

            os << prefix << "_" << number << "_" << i;
            t.id = os.str();
            t.number = number;
            t.color = color;
            t.isRack = false;
            t.isJoker = false;
            t.value = number;
            tilePool.push_back(std::move(t));
        }
    };

    // fill pool with normal tiles
    for (int i = 1; i <= 13; i++) {
        addTwo(TC::BLACK, i);
        addTwo(TC::BLUE, i);
        addTwo(TC::RED, i);
        addTwo(TC::YELLOW, i);
    }

    rummikub::common::Tile jokerBlack;
    jokerBlack.id = "joker_black";
    jokerBlack.number = 0;
    jokerBlack.color = TC::BLACK;
    jokerBlack.isRack = false;
    jokerBlack.isJoker = true;
    jokerBlack.value = 30;
    tilePool.push_back(std::move(jokerBlack));

    rummikub::common::Tile jokerRed;
    jokerRed.id = "joker_red";
    jokerRed.number = 0;
    jokerRed.color = TC::RED;
    jokerRed.isRack = false;
    jokerRed.isJoker = true;
    jokerRed.value = 30;
    tilePool.push_back(std::move(jokerRed));

    return tilePool;
}

  Game::Game(Lobby* lobby, std::vector<PlayerServerInfo> playerOrders, AIManager* aiManager, ConnectionManager* connectionManager){//constructor
    this->lobby = lobby;
    this->playerOrders = playerOrders;
    this->connectionManager = connectionManager;
    this->currentPlayerId = -1;
    this->tilePool = buildTilePool();
    turnNumber = 0;
    for(const PlayerServerInfo& player : playerOrders){
      first_meld_done[player.getPlayerId()] = false;
    }
    this->startedAt = time(nullptr);
    this->timerEnds = 20+10+time(nullptr);
    this->ruleEngine = new RuleEngine(30,false);
  };
  Game::~Game(){//destructor
    std::cout << "Game destructor called" << std::endl;//TODO
  };

  void Game::broadcastState_to_all_players(){
    for(PlayerServerInfo& player : playerOrders){
      lobby->updateGameState(player.getPlayerId());//a bit inefficient right now but works
    }
  }
  void Game::start(){
    currentPlayerId = playerOrders[0].getPlayerId();
    for(PlayerServerInfo& player : playerOrders){
      for(int i=0;i<10;i++){//TODO change to num tiles in beginning
        player.rack.push_back(tilePool.back());
        tilePool.pop_back();
      }
    }

    history.push_back(snapshot());    
  }

  TurnSnapshot Game::snapshot(){
    std::map<int, std::vector<rummikub::common::Tile>> racks;
    for(const auto &psi: this->playerOrders){
      racks[psi.playerId] = psi.rack;
    }
    return TurnSnapshot (std::to_string(rand()), time(nullptr), this->table, racks, currentPlayerId, turnNumber, turnNumber / playerOrders.size());
  }

  Message Game::create_private_gamestate_message(int playerId){
    //{"type":"broadcastPrivateState", "tiles":["R1","O13","BLU10","BLK7"],"playerId":2}
    nlohmann::json payload = {
    {"tiles", nlohmann::json::array()},
    };
    for(const PlayerServerInfo& player : playerOrders){
      if(player.getPlayerId() == playerId){
        for(const rummikub::common::Tile& tile : player.rack){
          payload["tiles"].push_back(tile);
        }
        break;
      }
    }
    return Message(rummikub::common::MessageType::BROADCASTPRIVATESTATE, payload);
  }

  Message Game::create_gamestate_message(){
    //{"type":"broadcastGameState","gameState":{list of TableSets, tilePool, currentPlayerId, timerEnds,turnNumber, roundNumber, state}}
    nlohmann::json tablesets = nlohmann::json::array();
    for(const rummikub::common::TableSet &set: this->table){
      tablesets.push_back(set);
    }
    nlohmann::json payload = {
    {"gameState", {
        {"tableSets", tablesets},
        {"tilePool", nlohmann::json::array()},
        {"currentPlayerId", currentPlayerId},
        {"timerEnds", timerEnds},
        {"turnNumber", turnNumber},
        {"roundNumber", turnNumber / playerOrders.size()},
        {"state", "TODO"}
      }},
    };
  
  // for(const rummikub::common::Tile& tile : this->tilePool){
  //   payload["gameState"]["tilePool"].push_back(tile);
  // }
  return Message(rummikub::common::MessageType::BROADCASTGAMESTATE, payload);
}

  void Game::drawTile(int playerId){
    if(playerId != currentPlayerId){
      std::cout << "Not this player's turn!.. ignoring for now" << std::endl;
      return;
    }
    if(tilePool.empty()){
      std::cout << "Tile pool empty!.. cannot draw" << std::endl;
    }else{
      Tile tile = tilePool.back();
      tilePool.pop_back();
      for(PlayerServerInfo& player : playerOrders){
        if(player.getPlayerId() == playerId){
          player.rack.push_back(tile);
          std::cout << "Player " << playerId << " drew tile " << tile.id << std::endl;
          break;
        }
      }
    }

    advance_to_next_player();
  }

  void Game::advance_to_next_player(){
    turnNumber++;
    currentPlayerId = playerOrders[turnNumber % playerOrders.size()].getPlayerId();
    // Take snapshot
    history.push_back(snapshot());
    timerEnds = time(nullptr) + 20; // TODO gametime config
    
    broadcastState_to_all_players();
  }

  void Game::reset_game_to(TurnSnapshot turnsnapshot){
    table = turnsnapshot.tableCopy;
    for(const auto& [pid, rackTiles] : turnsnapshot.playerRacksCopy){
      for(PlayerServerInfo& player : playerOrders){
        if(player.getPlayerId() == pid){
          player.rack = rackTiles;
          break;
        }
      }
    }
  }
  void Game::endTurn(int playerId){
    std::cout << "Player " << playerId << " ended turn." << std::endl;
    if(playerId != currentPlayerId){
      std::cout << "Not this player's turn!.. ignoring for now" << std::endl;
      return;
    }
    bool valid;
    if(first_meld_done[playerId]){
      // player has already done first meld
      valid = ruleEngine->validateTable(playerOrders, table, history.back(), playerId);
    }else{
      // player is doing first meld

      valid = ruleEngine->validateMeld(playerOrders, table, history.back(), playerId);
    }
    if(valid){
      first_meld_done[playerId] = true;
      std::cout << "Player " << playerId << " valid turn!" << std::endl;
    }else{
      std::cout << "Invalid turn by player " << playerId << std::endl;
      return;
    }
    advance_to_next_player();
  }
  void Game::resetTable(int playerId){
    if(playerId != currentPlayerId){
      std::cout << "Not this player's turn!.. ignoring for now" << std::endl;
      return;
    }
    reset_game_to(history.back());
    broadcastState_to_all_players();
  }


        // // Operations
        // void start();
        // void broadcastState();
        // void endTurn(int playerId);
        // void drawTile(int playerId);
        // void handleTimerEnds(int playerId);
        // TurnSnapshot snapshot();
        // void computeResults();
        // void finishRound();
        // void pauseGame();
        // void resumeGame();

