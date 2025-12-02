#include "game.h"
#include "common/message.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include "server/messageHandler.h"
#include "server/connectionManager.h"
#include "server/playerServerInfo.h"
#include "server/turnSnapshot.h"
#include "server/lobby.h"

#include <set>
#include <iterator>
#include <random>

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

    std::random_device rd;
    std::mt19937 gen(rd());
    std::shuffle(tilePool.begin(), tilePool.end(), gen);

    return tilePool;
}

Game::Game(Lobby* lobby, std::vector<PlayerServerInfo> playerOrders, AIManager* aiManager, ConnectionManager* connectionManager) {
  this->lobby = lobby;
  this->playerOrders = playerOrders;
  this->connectionManager = connectionManager;
  this->currentPlayerId = -1;
  this->tilePool = buildTilePool();
  turnNumber = 0;

  for (const PlayerServerInfo& player : playerOrders) {
    first_meld_done[player.getPlayerId()] = false;
  }

  auto [rounds, timer, extreme] = lobby->getSettings();

  this->startedAt = time(nullptr);
  this->timerEnds = startedAt + timer;
  this->ruleEngine = new RuleEngine(30,false);

  first_meld_done.clear();

  for (const PlayerServerInfo& player : this->playerOrders) {
    first_meld_done[player.getPlayerId()] = false;
  }
}

Game::~Game(){//destructor
  std::cout << "Game destructor called" << std::endl;//TODO
}


void Game::broadcastState_to_all_players(){
  lobby->updateGameState(-1);
}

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

TurnSnapshot Game::snapshot(){
  std::map<int, std::vector<rummikub::common::Tile>> racks;

  for (const auto &psi: playerOrders) {
    racks[psi.playerId] = psi.rack;
  }

  return TurnSnapshot (std::to_string(rand()), time(nullptr), table, racks, currentPlayerId, turnNumber, lobby->getRoundNumber());
}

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

Message Game::create_gamestate_message(){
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

  auto [rounds, timer, extreme] = lobby->getSettings();

  nlohmann::json payload = {
  {"gameState", {
      {"tableSets", tablesets},
      {"currentPlayerId", currentPlayerId},
      {"timerEnds", timerEnds},
      {"turnNumber", turnNumber},
      {"roundNumber", rounds},
      {"rackCounts", rackCounts}
    }}
  };

  return Message(rummikub::common::MessageType::BROADCASTGAMESTATE, payload);
}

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

void Game::advance_to_next_player(){
  turnNumber++;
  currentPlayerId = playerOrders[turnNumber % playerOrders.size()].getPlayerId();

  // Take snapshot
  history.push_back(snapshot());

  auto [rounds, timer, extreme] = lobby->getSettings();

  timerEnds = time(nullptr) + timer;

  broadcastState_to_all_players();
}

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
}

static std::set<rummikub::common::Tile> toTileSet(const std::vector<rummikub::common::Tile>& v) {
  return {v.begin(), v.end()};
}

static std::set<rummikub::common::Tile> getTableAsTiles(const std::vector<rummikub::common::TableSet>& table) {
  std::set<rummikub::common::Tile> res;

  for (const auto& set : table) {
    for (const auto& t : set.tiles) {
      res.insert(t);
    }
  }

  return res;
}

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

static std::set<rummikub::common::Tile> tilesPlayedFromRack(const std::vector<rummikub::common::Tile>& oldRack,
  const std::vector<rummikub::common::Tile>& newRack) {
  auto oldSet = toTileSet(oldRack);
  auto newSet = toTileSet(newRack);

  std::set<rummikub::common::Tile> res;

  std::set_difference(oldSet.begin(), oldSet.end(), newSet.begin(), newSet.end(),
    std::inserter(res, res.begin()));

  return res;
}

void Game::endTurn(int playerId){
  std::cout << "Player " << playerId << " wants to end turn" << std::endl;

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
    lobby->broadcastServerMessage("Server error: current player not found");
    return;
  }


  auto itOldRack = currSnap.playerRacksCopy.find(playerId);
  if (itOldRack == currSnap.playerRacksCopy.end()) {
    lobby->broadcastServerMessage("Server error: no previous rack snapshot");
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
      lobby->broadcastServerMessage("Illegal move: rack contains table tiles");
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
        lobby->broadcastServerMessage("Illegal move: table was modified");
      } else if (meldPoints < ruleEngine->getMinMeldPoints()) {
        lobby->broadcastServerMessage("Meld invalid: needs at least 30 points");
      } else {
        const bool meldValid = ruleEngine->validateMeld(playerOrders, table, currSnap, playerId);

        if (!meldValid) {
          lobby->broadcastServerMessage("Meld invalid: table was modified");
        } else {
          valid = true;
          first_meld_done[playerId] = true;
        }
      }
    } else {
      // normal turn logic

      if (!leastOne) {
        lobby->broadcastServerMessage("Invalid move: must play at least one tile");
      } else {
        const bool ok = ruleEngine->validateTable(playerOrders, table, currSnap, playerId);

        if (!ok) {
          lobby->broadcastServerMessage("Invalid move: table is invalid");
        } else {
          valid = true;
        }
      }
    }
  }

  // handle invalid
  if (!valid) {
    if (!timerEnded) {
      return;
    }

    resetTable(playerId);
    //drawTile(playerId);
    lobby->sendPrivateState(playerId);
    broadcastState_to_all_players();
    advance_to_next_player();
    return;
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
    lobby->broadcastServerMessage("Round finished! Player " + currPlayer->getPlayerName() + " won!");
    lobby->applyRoundResult(playerId, playerOrders);
    lobby->setState(Lobby::State::WAITING);

    broadcastState_to_all_players();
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

bool Game::applyClientState(int senderId, const std::vector<rummikub::common::TableSet>& newTable,
                            const std::vector<rummikub::common::Tile>& newRack, std::string& errorTxt) {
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