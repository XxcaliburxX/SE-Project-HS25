#include "game.h"
#include "common/message.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include "server/aiPlayer.h"
#include "server/messageHandler.h"
#include "server/connectionManager.h"
#include "server/playerServerInfo.h"
#include "server/turnSnapshot.h"
#include "server/lobby.h"
#include <set>
#include <iterator>
#include <random>
#include "server/aiManager.h"

/**
* @file game.cpp
* @brief Implements the Game class for managing game state and logic
*
* This source file contains the implementation of the Game class, which is responsible
* for managing the state of a Rummikub game instance on the server side.
*/

/**
* @brief Builds and returns a shuffled tile pool for the game
* @return A vector containing the shuffled tile pool
*
* This function creates a standard Rummikub tile pool consisting of 106 tiles (extended to 160),
* including two (extended to four) jokers. The tiles are then shuffled randomly before being returned.
*/
std::vector<rummikub::common::Tile> Game::buildTilePool(std::size_t numPlayers, Lobby* lobby) {
  this->lobby = lobby;
  using TC = rummikub::common::TileColor;

  const bool extendedPool       = numPlayers >= 5;
  const int  numCopies   = extendedPool ? 3 : 2;
  const int  jokerCopies = extendedPool ? 2 : 1;
  const int  numColors          = 4;
  const int  numPerColor    = 13;

  const int totalNormalTiles = numColors * numPerColor * numCopies;
  const int totalJokers = 2 * jokerCopies;

  std::vector<rummikub::common::Tile> tilePool;
  tilePool.reserve(totalNormalTiles + totalJokers);

  using TC = rummikub::common::TileColor;

  auto addCopies = [&](TC color, int number) {
      for (int i = 0; i < numCopies; i++) {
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
  for (int i = 1; i <= numPerColor; i++) {
      addCopies(TC::BLACK, i);
      addCopies(TC::BLUE, i);
      addCopies(TC::RED, i);
      addCopies(TC::YELLOW, i);
  }

  // fill pool with jokers
  if (!extendedPool) {
    rummikub::common::Tile jokerBlack;
    jokerBlack.id      = "joker_black";
    jokerBlack.number  = 0;
    jokerBlack.color   = TC::BLACK;
    jokerBlack.isRack  = false;
    jokerBlack.isJoker = true;
    jokerBlack.value   = 30;
    tilePool.push_back(std::move(jokerBlack));

    rummikub::common::Tile jokerRed;
    jokerRed.id      = "joker_red";
    jokerRed.number  = 0;
    jokerRed.color   = TC::RED;
    jokerRed.isRack  = false;
    jokerRed.isJoker = true;
    jokerRed.value   = 30;
    tilePool.push_back(std::move(jokerRed));
  } else {
    for (int i = 0; i < jokerCopies; i++) {
      rummikub::common::Tile jokerBlack;
      std::ostringstream os;
      os << "joker_black_" << i;

      jokerBlack.id      = os.str();
      jokerBlack.number  = 0;
      jokerBlack.color   = TC::BLACK;
      jokerBlack.isRack  = false;
      jokerBlack.isJoker = true;
      jokerBlack.value   = 30;
      tilePool.push_back(std::move(jokerBlack));

      rummikub::common::Tile jokerRed;
      std::ostringstream os2;
      os2 << "joker_red_" << i;

      jokerRed.id      = os2.str();
      jokerRed.number  = 0;
      jokerRed.color   = TC::RED;
      jokerRed.isRack  = false;
      jokerRed.isJoker = true;
      jokerRed.value   = 30;
      tilePool.push_back(std::move(jokerRed));
    }
  }

  auto [rounds, timer, extreme] = lobby->getSettings();

  std::random_device rd;
  std::mt19937 gen(rd());
  // Only add extreme tiles if extreme mode is enabled
  if (extreme) {
    const std::vector<int> subjokerNumbers = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};

    for (int subNum : subjokerNumbers) {
        rummikub::common::Tile subjoker;
        std::ostringstream sjOs;
        sjOs << "sj" << subNum;
        
        subjoker.id = sjOs.str();
        subjoker.number = subNum;
        subjoker.color = rummikub::common::TileColor::NONE;
        subjoker.isRack = false;
        subjoker.isJoker = false;
        subjoker.specialType = rummikub::common::SpecialType::SUBJOKER;
        subjoker.value = 15;  // Same as regular joker
        
        tilePool.push_back(std::move(subjoker));
    }

    // Locks prevent any modifications to groups they're in
    for (int i = 0; i < 4; i++) {
        rummikub::common::Tile lock;
        std::ostringstream lockOs;
        lockOs << "lock_" << i;
        
        lock.id = lockOs.str();
        lock.number = 0;
        lock.color = rummikub::common::TileColor::NONE;
        lock.isRack = false;
        lock.isJoker = false;
        lock.specialType = rummikub::common::SpecialType::LOCK;
        lock.value = 0;
        
        tilePool.push_back(std::move(lock));
    }

    // Bombs remove groups they target from the table
    for (int i = 0; i < 4; i++) {
        rummikub::common::Tile bomb;
        std::ostringstream bombOs;
        bombOs << "bomb_" << i;
        
        bomb.id = bombOs.str();
        bomb.number = 0;
        bomb.color = rummikub::common::TileColor::NONE;
        bomb.isRack = false;
        bomb.isJoker = false;
        bomb.specialType = rummikub::common::SpecialType::BOMB;
        bomb.value = 0;
        
        tilePool.push_back(std::move(bomb));
    }

    
    
    // Gold tiles add their number value to extreme points
    std::vector<int> normalTileIndices;
    
    // Collect indices of normal (non-special, non-joker) tiles
    for (size_t i = 0; i < tilePool.size(); i++) {
        if (!tilePool[i].isJoker && 
            tilePool[i].specialType == rummikub::common::SpecialType::NONE &&
            tilePool[i].color != rummikub::common::TileColor::NONE) {
            normalTileIndices.push_back(i);
        }
    }
    
    // Calculate 10% and randomly select those tiles
    int goldCount = static_cast<int>(std::ceil(normalTileIndices.size() * 0.10));
    std::shuffle(normalTileIndices.begin(), normalTileIndices.end(), gen);
    
    // Transform selected tiles to gold
    for (int i = 0; i < goldCount && i < static_cast<int>(normalTileIndices.size()); i++) {
        int idx = normalTileIndices[i];
        
        tilePool[idx].id = tilePool[idx].id + "_gold";
        tilePool[idx].specialType = rummikub::common::SpecialType::GOLD;
        // Value and color remain unchanged
    }
    
    // Poison tiles subtract their number value from extreme points

    std::vector<int> remainingNormalIndices;
    
    // Collect indices of STILL-NORMAL tiles (not gold, not special, not joker)
    for (size_t i = 0; i < tilePool.size(); i++) {
        if (!tilePool[i].isJoker && 
            tilePool[i].specialType == rummikub::common::SpecialType::NONE &&
            tilePool[i].color != rummikub::common::TileColor::NONE) {
            remainingNormalIndices.push_back(i);
        }
    }
    
    // Calculate 5% and randomly select from remaining
    int poisonCount = static_cast<int>(std::ceil(remainingNormalIndices.size() * 0.05));
    std::shuffle(remainingNormalIndices.begin(), remainingNormalIndices.end(), gen);
    
    // Transform selected tiles to poison
    for (int i = 0; i < poisonCount && i < static_cast<int>(remainingNormalIndices.size()); i++) {
        int idx = remainingNormalIndices[i];
        
        tilePool[idx].id = tilePool[idx].id + "_poison";
        tilePool[idx].specialType = rummikub::common::SpecialType::POISON;
        // Value and color remain unchanged
    }
  }

  
  std::shuffle(tilePool.begin(), tilePool.end(), gen);

  return tilePool;
}

/**
* @brief Constructs a Game object
* @param lobby Pointer to the Lobby managing this game
* @param playerOrders Vector of PlayerServerInfo representing the players in the game
* @param aiManager Pointer to the AIManager for handling AI players
* @param connectionManager Pointer to the ConnectionManager for managing player connections
*
* This constructor initializes the game state, including the tile pool, player orders,
* and game settings based on the lobby configuration.
*/
Game::Game(Lobby* lobby, std::vector<PlayerServerInfo> playerOrders, ConnectionManager* connectionManager, bool extremeMode) {
  this->lobby = lobby;
  this->playerOrders = playerOrders;
  this->connectionManager = connectionManager;
  this->currentPlayerId = -1;
  this->paused = false;
  this->pausedRemainingSeconds = 0;
  this->tilePool = buildTilePool(this->playerOrders.size(), lobby);
  turnNumber = 0;

  for (const PlayerServerInfo& player : playerOrders) {
    first_meld_done[player.getPlayerId()] = false;
  }

  if (isExtremeMode) {
    for (const auto& player : playerOrders) {
        extremePlayerStates[player.getPlayerId()] = 
            ExtremePlayerState(player.getPlayerId());
    }
}


  auto [rounds, timer, extreme] = lobby->getSettings();

  this->startedAt = time(nullptr);
  this->timerEnds = startedAt + timer;
  this->ruleEngine = new RuleEngine(30,false);

  first_meld_done.clear();


  for (const PlayerServerInfo& player : this->playerOrders) {
    first_meld_done[player.getPlayerId()] = false;
  }

  //initalize aiManager
  std::map<int, AIPlayer*> map;
  for (const auto& psi : playerOrders) {
    if(psi.isAI){
      map[psi.getPlayerId()] = new AIPlayer(psi.playerId, 0);
    }
  }
  this->aiManager = new AIManager(true, map, this);


  // Initialize extreme player states
  for (const auto& player : playerOrders) {
      extremePlayerStates[player.getPlayerId()] = 
          ExtremePlayerState(player.getPlayerId());
  }
}

/**
* @brief Destructor for the Game class
*
* This destructor cleans up resources used by the Game instance.
*/
Game::~Game(){
  std::cout << "Game destructor called" << std::endl;//TODO
  delete ruleEngine;
  delete aiManager;
}

/// @brief Broadcasts the current game state to all players in the game
void Game::broadcastState_to_all_players(){
  lobby->updateGameState(-1);
}

/// @brief Starts a new game by initializing the table, history, and player racks
void Game::start(){
  table.clear();
  history.clear();

  for (PlayerServerInfo& player : playerOrders) {
    player.rack.clear();
  }

  currentPlayerId = playerOrders[0].getPlayerId();

  for (PlayerServerInfo& player : playerOrders) {
    for (int i = 0; i < 14; i++) {
      player.rack.push_back(tilePool.back());
      tilePool.pop_back();
    }
  }

  history.push_back(snapshot());
}

/**
 * Calculate extreme mode points from tiles on the current table
 * Gold tiles: +number value
 * Poison tiles: -number value
 * Subjokers: +15 points
 * Locks: block the group (prevent modification)
 * Bombs: can destroy groups (special mechanic)
 */
int Game::calculateExtremePointsForCurrentTable() {
    if (!isExtremeMode) return 0;
    
    int totalPoints = 0;
    for (const auto& tableSet : table) {
        for (const auto& tile : tableSet.tiles) {
            if (tile.specialType == rummikub::common::SpecialType::GOLD) {
                totalPoints += tile.value;
            }
            else if (tile.specialType == rummikub::common::SpecialType::POISON) {
                totalPoints -= tile.value;
            }
            else if (tile.specialType == rummikub::common::SpecialType::SUBJOKER) {
                totalPoints += 15;
            }
        }
    }
    return totalPoints;
}



/// @brief Creates a snapshot of the current game state
/// @return A TurnSnapshot object representing the current game state
TurnSnapshot Game::snapshot(){
  std::map<int, std::vector<rummikub::common::Tile>> racks;

  for (const auto &psi: playerOrders) {
    racks[psi.playerId] = psi.rack;
  }

  return TurnSnapshot (std::to_string(rand()), time(nullptr), table, racks, currentPlayerId, turnNumber, lobby->getRoundNumber(), first_meld_done);
}

/// @brief Creates a private gamestate message for a specific player.
/// @param playerId The ID of the player for whom the message is created.
/// @return A Message object containing the private gamestate information.
Message Game::create_private_gamestate_message(int playerId){
  //{"type":"broadcastPrivateState", "tiles":["R1","O13","BLU10","BLK7"],"playerId":2}
  nlohmann::json payload = {
  {"tiles", nlohmann::json::array()},
  };

  for (const PlayerServerInfo& player : playerOrders) {
    if (player.getPlayerId() == playerId) {
      for (const rummikub::common::Tile& tile : player.rack) {
        payload["tiles"].push_back(tile);
      }
      break;
    }
  }

  return Message(rummikub::common::MessageType::BROADCASTPRIVATESTATE, payload);
}

/// @brief Creates a gamestate message for broadcasting to all players.
/// @return A Message object containing the gamestate information.
Message Game::create_gamestate_message() {
  // get table state
  nlohmann::json tablesets = nlohmann::json::array();
  for (const rummikub::common::TableSet& set : table) {
    tablesets.push_back(set);
  }

  // get rack counts
  nlohmann::json rackCounts = nlohmann::json::array();
  for (const auto& psi : playerOrders) {
    rackCounts.push_back({
        {"playerId", psi.getPlayerId()},
        {"rackCount", psi.rack.size()}
    });
  }

  nlohmann::json players = nlohmann::json::array();
  for (const auto& p : playerOrders) {

    players.push_back({
    {"playerId", p.getPlayerId()},
    {"playerName", p.getPlayerName()},
    {"isConnected", p.isConnected},
    {"isAI", p.isAI},
    {"avatar", p.getAvatar()}
    });
  }

  auto [rounds, timer, extreme] = lobby->getSettings();

  int timerRemaining;

  if (paused) {
    timerRemaining = pausedRemainingSeconds;
  } else {
    std::time_t now = time(nullptr);
    timerRemaining = static_cast<int>(std::max<std::time_t>(0, timerEnds - now));
  }

  nlohmann::json payload = {
  {"gameState", {
      {"tableSets", tablesets},
      {"currentPlayerId", currentPlayerId},
      {"timerEnds", timerRemaining},
      {"turnNumber", turnNumber},
      {"roundNumber", rounds},
      {"rackCounts", rackCounts},
      {"players", players}
    }}
  };

  if (isExtremeMode) {
    nlohmann::json extremeArray = nlohmann::json::array();
    for (const auto& psi : playerOrders) {
        int pid = psi.getPlayerId();
        int accum = extremePlayerStates[pid].accumulatedExtremePoints;
        extremeArray.push_back({"playerId", pid}, {"accumulated", accum});
    }
    payload["extremeData"] = extremeArray;
}


  return Message(rummikub::common::MessageType::BROADCASTGAMESTATE, payload);
}

/// @brief Handles a player's request to draw a tile from the tile pool.
/// @param playerId The ID of the player requesting to draw a tile.
void Game::drawTile(int playerId){
  if (playerId != currentPlayerId) {
    std::cout << "Not this player's turn!.. ignoring for now" << std::endl;
    return;
  }

  if (tilePool.empty()) {
    std::cout << "Tile pool empty!.. cannot draw" << std::endl;
  } else {
    Tile tile = tilePool.back();
    tilePool.pop_back();
    for (PlayerServerInfo& player : playerOrders) {
      if(player.getPlayerId() == playerId){
        player.rack.push_back(tile);
        std::cout << "Player " << playerId << " drew tile " << tile.id << std::endl;
        break;
      }
    }
  }
}

/// @brief Advances the game to the next player's turn.
void Game::advance_to_next_player(){
  paused = false;
  pausedRemainingSeconds = 0;

  turnNumber++;
  currentPlayerId = playerOrders[turnNumber % playerOrders.size()].getPlayerId();

  // Take snapshot
  history.push_back(snapshot());

  auto [rounds, timer, extreme] = lobby->getSettings();

  timerEnds = time(nullptr) + timer;

  broadcastState_to_all_players();
}

/// @brief Resets the game state to a previous turn snapshot.
/// @param turnsnapshot The TurnSnapshot object representing the state to reset to.
void Game::reset_game_to(TurnSnapshot turnsnapshot){
  table = turnsnapshot.tableCopy;

  for (const auto& [pid, rackTiles] : turnsnapshot.playerRacksCopy) {
    for (PlayerServerInfo& player : playerOrders) {
      if (player.getPlayerId() == pid) {
        player.rack = rackTiles;
        break;
      }
    }
  }

  for(const auto& [pid, meldDone] : turnsnapshot.first_meld_done) {
    first_meld_done[pid] = meldDone;
  }
}

/// @brief Converts a vector of Tiles to a set of Tiles.
/// @param v The vector of Tiles to convert.
/// @return A set containing the Tiles from the vector.
static std::set<rummikub::common::Tile> toTileSet(const std::vector<rummikub::common::Tile>& v) {
  return {v.begin(), v.end()};
}

/// @brief Converts the table sets to a set of tiles.
/// @param table The vector of TableSet objects representing the table.
/// @return A set containing all the tiles on the table.
static std::set<rummikub::common::Tile> getTableAsTiles(const std::vector<rummikub::common::TableSet>& table) {
  std::set<rummikub::common::Tile> res;

  for (const auto& set : table) {
    for (const auto& t : set.tiles) {
      res.insert(t);
    }
  }

  return res;
}

/// @brief Checks if two table structures are the same.
/// @param a The first vector of TableSet objects.
/// @param b The second vector of TableSet objects.
/// @return True if the table structures are the same, false otherwise.
static bool sameTableStructure(const std::vector<rummikub::common::TableSet>& a, const std::vector<rummikub::common::TableSet>& b) {
  if (a.size() != b.size()) return false;

  for (const auto& oldSet : a) {
    bool found = false;

    for (const auto& newSet : b) {
      if (rummikub::common::has_same_tiles((oldSet), newSet)) {
        found = true;
        break;
      }
    }

    if (!found) return false;
  }

  return true;
}

/// @brief Determines which tiles were played from a player's rack.
/// @param oldRack The player's rack before the turn.
/// @param newRack The player's rack after the turn.
/// @return A set of Tiles that were played from the rack.
static std::set<rummikub::common::Tile> tilesPlayedFromRack(const std::vector<rummikub::common::Tile>& oldRack,
  const std::vector<rummikub::common::Tile>& newRack) {
  auto oldSet = toTileSet(oldRack);
  auto newSet = toTileSet(newRack);

  std::set<rummikub::common::Tile> res;

  std::set_difference(oldSet.begin(), oldSet.end(), newSet.begin(), newSet.end(),
    std::inserter(res, res.begin()));

  return res;
}

/// @brief Handles a player's request to end their turn.
/// @param playerId The ID of the player requesting to end their turn.
void Game::endTurn(int playerId){
  std::cout << "Player " << playerId << " wants to end turn" << std::endl;

  if (paused) {
    std::cout << "Game is paused, ignoring ENDTURN" << std::endl;
    return;
  }

  if (playerId != currentPlayerId) {
    std::cout << "Not this player's turn!.. ignoring for now" << std::endl;
    return;
  }

  if (history.empty()) {
    std::cout << "No history snapshot available, cannot validate" << std::endl;
    return;
  }

  const TurnSnapshot& currSnap = history.back();

  PlayerServerInfo* currPlayer = nullptr;

  for (auto& p : playerOrders) {
    if (p.getPlayerId() == playerId) {
      currPlayer = &p;
      break;
    }
  }

  if (!currPlayer) {
    lobby->broadcastServerMessage("Server error: current player not found", -1);
    return;
  }


  auto itOldRack = currSnap.playerRacksCopy.find(playerId);
  if (itOldRack == currSnap.playerRacksCopy.end()) {
    lobby->broadcastServerMessage("Server error: no previous rack snapshot", -1);
    return;
  }

  const auto& oldRack = itOldRack->second;
  const auto& newRack = currPlayer->rack;

  auto oldRackSet = toTileSet(oldRack);
  auto newRackSet = toTileSet(newRack);

  const bool rackUnchanged  = oldRackSet == newRackSet;
  const bool tableUnchanged = sameTableStructure(currSnap.tableCopy, table);

  const bool timerEnded = time(nullptr) >= timerEnds;

  bool valid = false;

  // 1) player did nothing: draw tile
  if (tableUnchanged && rackUnchanged) {
    drawTile(playerId);
    lobby->sendPrivateState(playerId);
    valid = true;
  } else {
    // how many tiles played from rack
    auto playedTiles = tilesPlayedFromRack(oldRack, newRack);
    const bool leastOne = !playedTiles.empty();

    const bool rackHasMore = !std::includes(oldRackSet.begin(), oldRackSet.end(),
      newRackSet.begin(), newRackSet.end());

    if (rackHasMore) {
      lobby->broadcastServerMessage("Illegal move: rack contains table tiles", playerId);
    } else if (!first_meld_done[playerId]) {
      // initial meld logic
      std::vector<rummikub::common::TableSet> newSets;

      // get new sets in table
      for (const auto& set : table) {
        bool isNew = true;

        for (const auto& oldSet : currSnap.tableCopy) {
          if (rummikub::common::has_same_tiles(set, oldSet)) {
            isNew = false;
            break;
          }
        }

        if (isNew) newSets.push_back(set);
      }

      int meldPoints = 0;

      for (const auto& s : newSets) {
        meldPoints += ruleEngine->getSetPoints(s);
      }

      const bool tableValid = ruleEngine->validateTable(playerOrders, table, currSnap, playerId);

      if (!tableValid) {
        lobby->broadcastServerMessage("Illegal move: table was modified", playerId);
      } else if (meldPoints < ruleEngine->getMinMeldPoints()) {
        lobby->broadcastServerMessage("Meld invalid: needs at least 30 points", playerId);
      } else {
        const bool meldValid = ruleEngine->validateMeld(playerOrders, table, currSnap, playerId);

        if (!meldValid) {
          lobby->broadcastServerMessage("Meld invalid: table was modified", playerId);
        } else {
          valid = true;
          first_meld_done[playerId] = true;
        }
      }
    } else {
      // normal turn logic

      if (!leastOne) {
        lobby->broadcastServerMessage("Invalid move: must play at least one tile", playerId);
      } else {
        const bool ok = ruleEngine->validateTable(playerOrders, table, currSnap, playerId);

        if (!ok) {
          lobby->broadcastServerMessage("Invalid move: table is invalid", playerId);
        } else {
          valid = true;
        }
      }
    }
  }

  // handle invalid
  if (!valid) {
    if (!timerEnded) {
      lobby->broadcastValidation(playerId, false);
      return;
    }

    resetTable(playerId);
    drawTile(playerId);
    lobby->sendPrivateState(playerId);
    broadcastState_to_all_players();
    advance_to_next_player();
    return;
  }

  if (valid && isExtremeMode) {
    int runningPoints = calculateExtremePointsForCurrentTable();
    extremePlayerStates[playerId].confirmTurnPoints(runningPoints);
  }


  // handle valid
  int rackSize = 0;

  for (const auto& p : playerOrders) {
    if (p.getPlayerId() == playerId) {
      rackSize = p.rack.size();
      break;
    }
  }

  // player wins round logic
  if (rackSize == 0) {
    lobby->broadcastServerMessage("Round finished! Player " + currPlayer->getPlayerName() + " won!", -1);
    lobby->applyRoundResult(playerId, playerOrders);
    lobby->setState(Lobby::State::WAITING);

    broadcastState_to_all_players();
    return;
  }

  lobby->broadcastValidation(playerId, true);
  advance_to_next_player();
}

/// @brief Resets the game state to a previous turn snapshot.
/// @param playerId The ID of the player requesting the reset.
void Game::resetTable(int playerId){
  if (paused) {
    std::cout << "Game is paused, ignoring TABLERESET" << std::endl;
    return;
  }

  if(playerId != currentPlayerId){
    std::cout << "Not this player's turn!.. ignoring for now" << std::endl;
    return;
  }
  reset_game_to(history.back());
  broadcastState_to_all_players();
}

/// @brief Applies a client's proposed game state changes.
/// @param senderId The ID of the player sending the new state.
/// @param newTable The new table state proposed by the client.
/// @param newRack The new rack state proposed by the client.
/// @param errorTxt A string to hold any error messages.
/// @return True if the state changes were applied successfully, false otherwise.
bool Game::applyClientState(int senderId, const std::vector<rummikub::common::TableSet>& newTable,
                            const std::vector<rummikub::common::Tile>& newRack, std::string& errorTxt) {
  if (paused) {
    errorTxt = "Game is paused due to a disconnect";
    return false;
  }

  if (senderId != currentPlayerId) {
    errorTxt = "Only the current player can modify the table.";
    return false;
  }

  table = newTable;

  bool found = false;

  for (auto& p : playerOrders) {
    if (p.getPlayerId() == senderId) {
      p.rack = newRack;
      found = true;
      break;
    }
  }

  if (!found) {
    errorTxt = "Server error: player not found in game.";
    return false;
  }

  return true;
}

/// @brief Removes a player from the game.
/// @param playerId The ID of the player to remove.
/// @return True if the game should end (less than 2 players remain), false otherwise
bool Game::removePlayer(int playerId) {
  auto it = std::find_if(playerOrders.begin(), playerOrders.end(),
    [playerId](const PlayerServerInfo& p){return p.getPlayerId() == playerId;});

  if (it == playerOrders.end()) return playerOrders.size() < 2;

  const bool wasCurrentTurn = currentPlayerId == playerId;
  const std::size_t removedOrderIndex = static_cast<std::size_t>(it - playerOrders.begin());


  if (wasCurrentTurn && !history.empty()) {
    reset_game_to(history.back());
  }

  playerOrders.erase(it);
  first_meld_done.erase(playerId);

  if (playerOrders.size() < 2) {
    currentPlayerId = playerOrders.empty() ? -1 : playerOrders[0].getPlayerId();
    return true;
  }

  if (wasCurrentTurn) {
    std::size_t nextOrderIndex = (removedOrderIndex >= playerOrders.size()) ? 0 : removedOrderIndex;
    currentPlayerId = playerOrders[nextOrderIndex].getPlayerId();

    auto [rounds, timer, extreme] = lobby->getSettings();

    timerEnds = time(nullptr) + timer;

    history.push_back(snapshot());
  }

  return false;
}

void Game::pauseGame(int disconnectId, int timeoutSeconds) {
  if (paused) return;

  std::time_t now = time(nullptr);

  int remainingTime = static_cast<int>(std::max<std::time_t>(0, timerEnds - now));
  pausedRemainingSeconds = remainingTime;
  paused = true;

  std::cout << "Game paused due to disconnect of player " << disconnectId << " with " << remainingTime << " seconds remaining" << std::endl;

  broadcastState_to_all_players();
}

void Game::resumeGame() {
  if (!paused) return;

  std::time_t now = time(nullptr);
  timerEnds = now + pausedRemainingSeconds;
  paused = false;

  std::cout << "Game: resumed, timer set to " << pausedRemainingSeconds << " seconds" << std::endl;

  broadcastState_to_all_players();
}


void Game::checkAIPlayers(){
  for (const PlayerServerInfo& player : playerOrders) {
    if (player.isAI) {
      if(player.playerId != currentPlayerId) {
        continue;
      }
      int aiId = player.getPlayerId();
      this->aiManager->makeMove(aiId);
      break;
    }
  }
}