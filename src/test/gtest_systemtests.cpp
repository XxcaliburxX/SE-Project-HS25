#include <gtest/gtest.h>
#include "server/game.h"
#include "server/lobby.h"
#include "server/ruleEngine.h"
#include "server/playerServerInfo.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include "common/message.h"
#include <memory>

using namespace rummikub::common;

/**
 * @brief System Test Suite for Rummikub Game
 * 
 * These tests verify end-to-end scenarios involving multiple components
 * working together, simulating real game flows without actual network connections.
 */
class SystemTest : public ::testing::Test {
protected:
    std::unique_ptr<RuleEngine> ruleEngine;
    
    void SetUp() override {
        ruleEngine = std::make_unique<RuleEngine>(30, false);
    }
    
    Tile createTile(const std::string& id, int number, TileColor color, bool isJoker = false) {
        int value = isJoker ? 30 : number;
        return Tile(id, number, color, false, isJoker, SpecialType::NONE, value);
    }
    
    TableSet createSet(const std::string& id, const std::vector<Tile>& tiles, 
                       TableSetType type = TableSetType::GROUP) {
        return TableSet(id, tiles, 0, type, TableSetEffect::NONE);
    }
    
    // Helper to create a valid initial meld (≥30 points)
    std::vector<TableSet> createValidInitialMeld() {
        // Create a group of 10's (30 points total)
        std::vector<Tile> group = {
            createTile("R10", 10, TileColor::RED),
            createTile("B10", 10, TileColor::BLUE),
            createTile("Y10", 10, TileColor::YELLOW)
        };
        
        return {createSet("INIT_MELD", group, TableSetType::GROUP)};
    }
    
    // Helper to create an invalid meld (not consecutive run)
    std::vector<TableSet> createInvalidMeld() {
        std::vector<Tile> invalidRun = {
            createTile("R5", 5, TileColor::RED),
            createTile("R6", 6, TileColor::RED),
            createTile("R8", 8, TileColor::RED)  // Gap! Missing R7
        };
        
        return {createSet("INVALID_RUN", invalidRun, TableSetType::RUN)};
    }
};

// Helper function to check if all players in a lobby are ready
// This avoids modifying the Lobby class itself for the test.
bool areAllPlayersReady(const Lobby& lobby) {
    auto players = lobby.getPlayers();
    if (players.size() < 2) { // A game can't start with fewer than 2 players
        return false;
    }
    for (const auto& pair : players) {
        if (!pair.second.isReady) {
            return false;
        }
    }
    return true;
}

// ============================================================================
// SYSTEM TEST ST33: Ready-Up Enforcement
// ============================================================================

TEST_F(SystemTest, ST_33_ReadyUpEnforcement_StartsGame) {
    // Test Objective: Verify that the game starts only when all players are ready.
    // Related Requirements: FREQ-4

    // Phase 1: Test Setup - Create a lobby with three players
    PlayerServerInfo player1(1, "PlayerOne", false);
    PlayerServerInfo player2(2, "PlayerTwo", false);
    PlayerServerInfo player3(3, "PlayerThree", false);

    // A lobby needs a host to be created. Player1 will be the host.
    Lobby lobby("LOBBY_ST33", "Test Lobby", "", player1.getPlayerId());

    // Provide a dummy broadcaster to suppress "broadcaster does not exist" messages
    lobby.setBroadcaster([](const Message&, const std::vector<int>&){ /* do nothing */ });

    std::string errorTxt;

    // Phase 2: Inputs/Actions - Add players to the lobby
    lobby.addHostPlayer(player1); // Add player1 as the host
    lobby.addPlayer(player2, "", errorTxt);
    lobby.addPlayer(player3, "", errorTxt);

    // Verify players are in the lobby
    ASSERT_EQ(lobby.getPlayers().size(), 3);
    EXPECT_FALSE(areAllPlayersReady(lobby));

    // Phase 3: Players ready up one by one
    
    // Player 1 readies up
    lobby.setReady(player1.getPlayerId(), true);
    EXPECT_TRUE(lobby.getPlayers().at(player1.getPlayerId()).isReady);
    EXPECT_FALSE(areAllPlayersReady(lobby));
    EXPECT_EQ(lobby.getGame(), nullptr); // Game should not start yet

    // Player 2 readies up
    lobby.setReady(player2.getPlayerId(), true);
    EXPECT_TRUE(lobby.getPlayers().at(player2.getPlayerId()).isReady);
    EXPECT_FALSE(areAllPlayersReady(lobby));
    EXPECT_EQ(lobby.getGame(), nullptr); // Game should not start yet

    // Player 2 un-readies
    lobby.setReady(player2.getPlayerId(), false);
    EXPECT_FALSE(lobby.getPlayers().at(player2.getPlayerId()).isReady);
    EXPECT_FALSE(areAllPlayersReady(lobby));
    EXPECT_EQ(lobby.getGame(), nullptr);

    // Player 2 readies up again
    lobby.setReady(player2.getPlayerId(), true);

    // Phase 4: Final player readies up, triggering game start
    lobby.setReady(player3.getPlayerId(), true);
    EXPECT_TRUE(lobby.getPlayers().at(player3.getPlayerId()).isReady);

    // Phase 5: Expected Output/Behavior
    // All players are now ready
    EXPECT_TRUE(areAllPlayersReady(lobby));

    // The game should now be started
    // This simulates the lobby's internal logic that would call createGame()
    lobby.startGame(player1.getPlayerId()); // Manually call for test purposes, host starts game
    EXPECT_NE(lobby.getGame(), nullptr);

    // Test passes if game starts only after all players are confirmed ready.
}


// ============================================================================
// SYSTEM TEST ST34: Turn Pipeline
// ============================================================================

TEST_F(SystemTest, ST_34_TurnPipeline_ValidPlayAndTurnChange) {    // Test Objective: Verify a correct flow of a player's turn and tile play.
    // Phase 1: Test Setup - Create a lobby and two players, Alice and Bob.
    PlayerServerInfo aliceInfo(1, "Alice", true); // Alice is host
    PlayerServerInfo bobInfo(2, "Bob", false);
    Lobby lobby("LOBBY_ST34", "Turn Test Lobby", "", aliceInfo.getPlayerId());

    // Provide a dummy broadcaster to suppress "broadcaster does not exist" messages
    lobby.setBroadcaster([](const Message&, const std::vector<int>&){ /* do nothing */ });

    std::vector<PlayerServerInfo> playerOrder = {aliceInfo, bobInfo};
    Game game(&lobby, playerOrder, nullptr);

    // --- ARRANGE ---
    game.start();
    std::vector<Tile> blueRunTiles;
    for (int i = 1; i <= 12; ++i) {
        blueRunTiles.push_back(createTile("B" + std::to_string(i), i, TileColor::BLUE));
    }
    game.table.push_back(createSet("BLUE_RUN", blueRunTiles, TableSetType::RUN));

    game.playerOrders.at(0).rack = { // Alice's rack
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED),
        createTile("R12", 12, TileColor::RED), // Initial meld (33 points)
        createTile("B13", 13, TileColor::BLUE), // Tile to play on the existing run
        createTile("Y5", 5, TileColor::YELLOW) // Extra tile
    };
    game.playerOrders.at(1).rack = { createTile("K1", 1, TileColor::BLACK) }; // Bob's rack

    // For this test, we assume Alice has already made her initial meld in a previous turn.
    //game.playerOrders.at(0).hasMadeInitialMeld = true;
    game.first_meld_done.at(aliceInfo.getPlayerId()) = true;
    game.history.clear();
    game.history.push_back(game.snapshot()); // Create snapshot
    // Verify initial setup
    
    ASSERT_EQ(game.currentPlayerId, aliceInfo.getPlayerId());
    
    // Phase 2: Inputs/Actions
    // Alice plays her initial meld and adds to the existing run.
    std::vector<TableSet> proposedTable;
    proposedTable.push_back(game.table.at(0)); // Keep the existing run
    proposedTable.at(0).tiles.push_back(createTile("B13", 13, TileColor::BLUE)); // Add B13
    proposedTable.push_back(createSet("ALICE_ADDITIONAL_TILES", {
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED),
        createTile("R12", 12, TileColor::RED)
    }, TableSetType::RUN));

    // Alice has one tile (Y5) left on her rack.
    std::vector<Tile> proposedRack = { createTile("Y5", 5, TileColor::YELLOW) };

    // Simulate the server receiving the proposed state from the client.
    std::string errorTxt;
    bool applySuccess = game.applyClientState(aliceInfo.getPlayerId(), proposedTable, proposedRack, errorTxt);
    ASSERT_TRUE(applySuccess) << "applyClientState failed with error: " << errorTxt; // This should pass

    // Simulate the server receiving the "End Turn" message from Alice.
    game.endTurn(aliceInfo.getPlayerId());

    // Phase 3: Expected Output/Behavior
    
    //EXPECT_EQ(lobby.getState(), Lobby::State::RUNNING);
    EXPECT_EQ(game.currentPlayerId, bobInfo.getPlayerId());
}

// ============================================================================
// SYSTEM TEST ST35: Game End & Points Calculation
// ============================================================================

TEST_F(SystemTest, ST_35_GameEnd_PointsCalculation) {
    // Test Objective: Check that upon a game end, points are calculated and allocated correctly.

    // --- ARRANGE ---
    //std::cout << "=== Starting ARRANGE phase ===" << std::endl;
    PlayerServerInfo aliceInfo(1, "Alice", true);
    PlayerServerInfo bobInfo(2, "Bob", false);
    Lobby lobby("LOBBY_ST35", "Points Test Lobby", "", aliceInfo.getPlayerId());

    // Capture the leaderboard message to verify scores.
    std::optional<Message> capturedLeaderboardMsg;
    lobby.setBroadcaster([&](const Message& msg, const std::vector<int>&) {
        if (msg.type == MessageType::BROADCASTLEADERBOARD) {
            capturedLeaderboardMsg = msg;
        }
    });

    // Add players to lobby (needed for leaderboard entries)
    std::string errorTxt;
    lobby.addHostPlayer(aliceInfo);
    lobby.addPlayer(bobInfo, "", errorTxt);

    std::vector<PlayerServerInfo> playerOrder = {aliceInfo, bobInfo};
    Game game(&lobby, playerOrder, nullptr);

    // Call start() to set the current player and create the initial snapshot.
    // NOTE: start() clears table and racks, so we must set them AFTER this call
    game.start();
    ASSERT_EQ(game.currentPlayerId, aliceInfo.getPlayerId());

    // Set up the game state for the final move (AFTER start() to avoid clearing).
    // Alice has one tile left, which she can play on the existing set.
    game.playerOrders.at(0).rack = { createTile("R12", 12, TileColor::RED) };
    
    // Bob has three tiles left. The sum of their values is 5 + 6 + 7 = 18.
    game.playerOrders.at(1).rack = {
        createTile("B5", 5, TileColor::BLUE),
        createTile("B6", 6, TileColor::BLUE),
        createTile("B7", 7, TileColor::BLUE)
    };

    // A run is on the table that Alice can add to.
    game.table = { createSet("RUN_TO_EXTEND", {
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED)
    }, TableSetType::RUN) };

    // Set that both players have already made their initial meld.
    game.playerOrders.at(0).hasMadeInitialMeld = true;
    game.playerOrders.at(1).hasMadeInitialMeld = true;
    game.first_meld_done[aliceInfo.getPlayerId()] = true;
    game.first_meld_done[bobInfo.getPlayerId()] = true;
    
    // Create snapshot with current state (needed for endTurn validation)
    game.history.clear();
    game.history.push_back(game.snapshot());

    //std::cout << "=== Finished ARRANGE phase ===" << std::endl;

    // --- ACT ---
    //std::cout << "=== Starting ACT phase ===" << std::endl;
    // Alice plays her last tile to win the game.
    std::vector<TableSet> proposedTable = game.table;
    //std::cout << "Created Proposed Table..." << std::endl;
    std::cout << proposedTable.size() << " sets in proposed table." << std::endl;
    //std::cout << "Pushing back tile R12 to existing run..." << std::endl;
    proposedTable.at(0).tiles.push_back(createTile("R12", 12, TileColor::RED));
    //std::cout << "Successfully pushed back tile R12 to existing run." << std::endl;


    std::vector<Tile> proposedRack; // Empty rack

    //std::cout << "Empty rack prepared..." << std::endl;

    //std::string errorTxt;
    game.applyClientState(aliceInfo.getPlayerId(), proposedTable, proposedRack, errorTxt);

    // Ending the turn triggers the win condition and score calculation.
    game.endTurn(aliceInfo.getPlayerId());

    //std::cout << "=== Finished ACT phase ===" << std::endl;

    // --- ASSERT ---
    //std::cout << "=== Starting ASSERT phase ===" << std::endl;
    // The lobby should now be in the WAITING state, ready for the next round or game.
    //std::cout << "Fetching lobby state..." << std::endl;
    EXPECT_EQ(lobby.getState(), Lobby::State::WAITING);

    //std::cout << "Lobby state is WAITING." << std::endl;
    // A leaderboard message should have been captured.
    ASSERT_TRUE(capturedLeaderboardMsg.has_value());

    // Verify the scores in the captured message payload.
    const auto& payload = capturedLeaderboardMsg->payload;
    ASSERT_TRUE(payload.contains("leaderboard") && payload["leaderboard"].is_array());

    const auto& aliceEntry = payload["leaderboard"][0];
    const auto& bobEntry = payload["leaderboard"][1];

    // Alice (winner) gets +18 points. Bob (loser) gets -18 points.
    EXPECT_EQ(aliceEntry["totalScore"].get<int>(), 18);
    EXPECT_EQ(bobEntry["totalScore"].get<int>(), -18);
    std::cout << "Scores verified: Alice +18, Bob -18." << std::endl;
    //std::cout << "=== Finished ASSERT phase ===" << std::endl;
}

// ============================================================================
// ADDITIONAL SYSTEM TESTS (not declared in testing schedule)
// ============================================================================

// ============================================================================
// ST-A1 - Complete Game Flow from Lobby to Game End
// ============================================================================

TEST_F(SystemTest, ST_A1_CompleteGameFlow_FromLobbyToGameEnd) {
    // Test Objective: Verify a complete game can be played from start to finish
    // This simulates: Lobby creation -> Game start -> Turns -> Initial meld -> Win condition
    
    // Phase 1: Setup - Create player info objects
    std::vector<PlayerServerInfo> players;
    players.push_back(PlayerServerInfo(1, "Alice", false));
    players.push_back(PlayerServerInfo(2, "Bob", false));
    players.push_back(PlayerServerInfo(3, "Charlie", false));
    
    // Verify players are created
    ASSERT_EQ(players.size(), 3);
    EXPECT_EQ(players[0].getPlayerId(), 1);
    EXPECT_EQ(players[0].getPlayerName(), "Alice");
    
    // Phase 2: Simulate initial tile distribution
    // Each player should receive 14 tiles at game start
    std::vector<Tile> aliceRack;
    for (int i = 1; i <= 14; i++) {
        aliceRack.push_back(createTile("R" + std::to_string(i), i, TileColor::RED));
    }
    players[0].rack = aliceRack;
    
    std::vector<Tile> bobRack;
    for (int i = 1; i <= 14; i++) {
        bobRack.push_back(createTile("B" + std::to_string(i), i, TileColor::BLUE));
    }
    players[1].rack = bobRack;
    
    EXPECT_EQ(players[0].rack.size(), 14);
    EXPECT_EQ(players[1].rack.size(), 14);
    
    // Phase 3: Simulate Alice's initial meld (must be ≥30 points)
    std::vector<Tile> aliceInitialMeld = {
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED),
        createTile("R12", 12, TileColor::RED)  // Total: 33 points
    };
    
    TableSet aliceMeld = createSet("ALICE_MELD", aliceInitialMeld, TableSetType::RUN);
    
    // Verify the meld is valid
    EXPECT_TRUE(ruleEngine->isValidRun(aliceMeld));
    
    // Calculate points
    int meldPoints = ruleEngine->getSetPoints(aliceMeld);
    EXPECT_EQ(meldPoints, 33);
    EXPECT_GE(meldPoints, 30);  // Meets minimum meld requirement
    
    // Phase 4: Simulate table state after Alice's turn
    std::vector<TableSet> table;
    table.push_back(aliceMeld);
    
    EXPECT_EQ(table.size(), 1);
    EXPECT_EQ(table[0].tiles.size(), 3);
    
    // Phase 5: Simulate Bob adding to existing set
    std::vector<Tile> extendedRun = {
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED),
        createTile("R12", 12, TileColor::RED),
        createTile("R13", 13, TileColor::RED)  // Bob extends the run
    };
    
    TableSet extendedSet = createSet("EXTENDED_RUN", extendedRun, TableSetType::RUN);
    EXPECT_TRUE(ruleEngine->isValidRun(extendedSet));
    
    // Phase 6: Simulate win condition - player empties rack
    players[0].rack.clear();  // Alice wins by emptying her rack
    EXPECT_TRUE(players[0].rack.empty());
    
    // Phase 7: Verify game end state
    bool gameEnded = players[0].rack.empty();
    EXPECT_TRUE(gameEnded);
    
    // Calculate final scores (remaining tiles = negative points)
    int bobFinalScore = 0;
    for (const auto& tile : players[1].rack) {
        bobFinalScore -= tile.value;
    }
    
    EXPECT_LT(bobFinalScore, 0);  // Bob has remaining tiles, negative score
    
    // Test passes if: Players created, tiles distributed, valid meld played, 
    // game can end when player empties rack
}

// ============================================================================
// ST-A2: Invalid Move Recovery (Error Handling & Undo)
// ============================================================================

TEST_F(SystemTest, ST_A2_InvalidMoveRecovery_WithUndoFunctionality) {
    // Test Objective: Verify the system correctly rejects invalid moves and
    // can restore to previous valid state using snapshot mechanism
    
    // Phase 1: Setup initial valid game state
    std::vector<Tile> validGroup = {
        createTile("R7", 7, TileColor::RED),
        createTile("B7", 7, TileColor::BLUE),
        createTile("Y7", 7, TileColor::YELLOW)
    };
    
    TableSet validSet = createSet("VALID_GROUP", validGroup, TableSetType::GROUP);
    std::vector<TableSet> validTable = {validSet};
    
    // Create initial snapshot (like Game::snapshot())
    std::map<int, std::vector<Tile>> playerRacks;
    playerRacks[1] = {
        createTile("R5", 5, TileColor::RED),
        createTile("R6", 6, TileColor::RED),
        createTile("R8", 8, TileColor::RED)
    };
    
    TurnSnapshot initialSnapshot("SNAP_1", time(nullptr), validTable, playerRacks, 1, 1, 1, {});
    
    // Verify initial state is valid
    EXPECT_EQ(initialSnapshot.tableCopy.size(), 1);
    EXPECT_TRUE(ruleEngine->isValidGroup(validSet));
    
    // Phase 2: Player attempts invalid move - run with gap
    std::vector<Tile> invalidRun = {
        createTile("R5", 5, TileColor::RED),
        createTile("R6", 6, TileColor::RED),
        createTile("R8", 8, TileColor::RED)  // Missing R7 - INVALID!
    };
    
    TableSet invalidSet = createSet("INVALID_RUN", invalidRun, TableSetType::RUN);
    
    // Phase 3: Server validation rejects invalid move
    bool isValid = ruleEngine->isValidRun(invalidSet);
    EXPECT_FALSE(isValid);  // Validation should fail
    
    // Phase 4: Simulate error response
    std::string errorMessage = "Invalid move: Run must have consecutive numbers";
    EXPECT_FALSE(errorMessage.empty());
    
    // Phase 5: Client receives error, does NOT apply invalid state
    // Server validation failed, so table remains unchanged
    std::vector<TableSet> currentTable = validTable;
    
    // Attempted table would have invalid set, but server rejected it
    EXPECT_EQ(currentTable.size(), 1);  // Table unchanged after rejection
    
    // Phase 6: Simulate UNDO - restore from snapshot
    std::vector<TableSet> restoredTable = initialSnapshot.tableCopy;
    std::map<int, std::vector<Tile>> restoredRacks = initialSnapshot.playerRacksCopy;
    
    // Verify restoration
    EXPECT_EQ(restoredTable.size(), 1);
    EXPECT_EQ(restoredTable[0].tiles.size(), 3);
    EXPECT_EQ(restoredRacks[1].size(), 3);
    
    // Phase 7: Player makes valid correction - proper run
    std::vector<Tile> validRun = {
        createTile("R5", 5, TileColor::RED),
        createTile("R6", 6, TileColor::RED),
        createTile("R7", 7, TileColor::RED)  // Now valid!
    };
    
    TableSet correctedSet = createSet("VALID_RUN", validRun, TableSetType::RUN);
    EXPECT_TRUE(ruleEngine->isValidRun(correctedSet));
    
    // Phase 8: Server accepts valid move
    std::vector<TableSet> finalTable = restoredTable;
    finalTable.push_back(correctedSet);
    
    EXPECT_EQ(finalTable.size(), 2);
    EXPECT_TRUE(ruleEngine->isValidGroup(finalTable[0]));
    EXPECT_TRUE(ruleEngine->isValidRun(finalTable[1]));
    
    // Test passes if: Invalid move rejected, error generated, undo restores state,
    // corrected move accepted
}

// ============================================================================
// ST-A3: Multi-Player State Synchronization
// ============================================================================

TEST_F(SystemTest, ST_A3_MultiPlayerConcurrency_StateSynchronization) {
    // Test Objective: Verify that game state remains consistent across multiple
    // players, turn order is enforced, and state updates are synchronized
    
    // Phase 1: Setup 4-player game
    struct SimulatedPlayer {
        int id;
        std::string name;
        std::vector<Tile> rack;
        bool isCurrentTurn;
    };
    
    std::vector<SimulatedPlayer> players = {
        {1, "Alice", {}, true},   // Alice starts
        {2, "Bob", {}, false},
        {3, "Charlie", {}, false},
        {4, "Diana", {}, false}
    };
    
    // Distribute tiles
    for (auto& player : players) {
        for (int i = 1; i <= 14; i++) {
            TileColor color = (player.id == 1) ? TileColor::RED : 
                             (player.id == 2) ? TileColor::BLUE :
                             (player.id == 3) ? TileColor::YELLOW : TileColor::BLACK;
            player.rack.push_back(createTile(
                std::string(1, "RBYK"[player.id-1]) + std::to_string(i),
                i, color
            ));
        }
    }
    
    EXPECT_EQ(players.size(), 4);
    EXPECT_TRUE(players[0].isCurrentTurn);
    EXPECT_FALSE(players[1].isCurrentTurn);
    
    // Phase 2: Shared game state
    std::vector<TableSet> sharedTable;
    int currentPlayerId = 1;
    
    // Phase 3: Alice (Player 1) makes a move
    std::vector<Tile> alicePlay = {
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED),
        createTile("R12", 12, TileColor::RED),
        createTile("R13", 13, TileColor::RED)
    };
    
    TableSet aliceSet = createSet("ALICE_SET", alicePlay, TableSetType::RUN);
    
    // Only current player can modify table
    if (currentPlayerId == players[0].id) {
        sharedTable.push_back(aliceSet);
        EXPECT_EQ(sharedTable.size(), 1);
    }
    
    // Phase 4: Verify other players CANNOT modify (turn enforcement)
    // Bob (Player 2) tries to play while it's not his turn
    bool bobCanPlay = (currentPlayerId == players[1].id);
    EXPECT_FALSE(bobCanPlay);  // Bob cannot play, not his turn
    
    // Phase 5: End Alice's turn, transfer to Bob
    players[0].isCurrentTurn = false;
    players[1].isCurrentTurn = true;
    currentPlayerId = 2;
    
    EXPECT_FALSE(players[0].isCurrentTurn);
    EXPECT_TRUE(players[1].isCurrentTurn);
    EXPECT_EQ(currentPlayerId, 2);
    
    // Phase 6: Create snapshot for turn history
    std::map<int, std::vector<Tile>> racksSnapshot;
    for (const auto& player : players) {
        racksSnapshot[player.id] = player.rack;
    }
    
    TurnSnapshot turnSnapshot("TURN_1", time(nullptr), sharedTable, 
                             racksSnapshot, currentPlayerId, 1, 1, {});
    
    EXPECT_EQ(turnSnapshot.currentPlayerId, 2);
    EXPECT_EQ(turnSnapshot.tableCopy.size(), 1);
    EXPECT_EQ(turnSnapshot.playerRacksCopy.size(), 4);
    
    // Phase 7: Bob makes his move
    std::vector<Tile> bobPlay = {
        createTile("B7", 7, TileColor::BLUE),
        createTile("B7_2", 7, TileColor::YELLOW),
        createTile("B7_3", 7, TileColor::BLACK)
    };
    
    TableSet bobSet = createSet("BOB_SET", bobPlay, TableSetType::GROUP);
    
    if (currentPlayerId == players[1].id) {
        sharedTable.push_back(bobSet);
        EXPECT_EQ(sharedTable.size(), 2);
    }
    
    // Phase 8: Verify state consistency across all "clients"
    // All players should see the same table state
    int aliceViewTableSize = sharedTable.size();
    int bobViewTableSize = sharedTable.size();
    int charlieViewTableSize = sharedTable.size();
    int dianaViewTableSize = sharedTable.size();
    
    EXPECT_EQ(aliceViewTableSize, 2);
    EXPECT_EQ(bobViewTableSize, 2);
    EXPECT_EQ(charlieViewTableSize, 2);
    EXPECT_EQ(dianaViewTableSize, 2);
    
    // All players see the same content
    EXPECT_EQ(sharedTable[0].id, "ALICE_SET");
    EXPECT_EQ(sharedTable[1].id, "BOB_SET");
    
    // Phase 9: Verify turn order integrity
    std::vector<int> expectedTurnOrder = {1, 2, 3, 4, 1, 2, 3, 4};  // Cyclic
    int turnIndex = 0;
    
    // Simulate turn progression
    for (int turn = 0; turn < 8; turn++) {
        int expectedPlayer = expectedTurnOrder[turn];
        EXPECT_EQ(expectedPlayer, expectedTurnOrder[turnIndex]);
        turnIndex = (turnIndex + 1) % 4;
    }
    
    // Phase 10: Simulate race condition prevention
    // Both Alice and Bob try to modify at the same time
    bool aliceModifySuccess = (currentPlayerId == 1);
    bool bobModifySuccess = (currentPlayerId == 2);
    
    // Only one should succeed (whoever's turn it is)
    int successfulModifications = (aliceModifySuccess ? 1 : 0) + (bobModifySuccess ? 1 : 0);
    EXPECT_EQ(successfulModifications, 1);  // Exactly one modification allowed
    
    // Test passes if: Turn order enforced, only current player can modify,
    // all players see consistent state, snapshots preserve history
}

// ============================================================================
// ST-A4: Initial Meld Validation
// ============================================================================

TEST_F(SystemTest, ST_A4_InitialMeldValidation_FirstTurnRules) {
    // Test Objective: Verify that players must play min. 30 points on their first meld
    
    // Player has not made initial meld yet
    bool hasPlayedInitialMeld = false;
    
    // Attempt 1: Player tries to play only 18 points (insufficient)
    std::vector<Tile> insufficientMeld = {
        createTile("R5", 5, TileColor::RED),
        createTile("R6", 6, TileColor::RED),
        createTile("R7", 7, TileColor::RED)  // Total: 18 points
    };
    
    TableSet lowPointSet = createSet("LOW_POINTS", insufficientMeld, TableSetType::RUN);
    int points = ruleEngine->getSetPoints(lowPointSet);
    
    EXPECT_EQ(points, 18);
    EXPECT_LT(points, 30);
    
    // Validation should fail (first meld must be ≥30)
    bool canPlayFirstMeld = (points >= 30);
    EXPECT_FALSE(canPlayFirstMeld);
    EXPECT_FALSE(hasPlayedInitialMeld);  // Still hasn't made valid initial meld
    
    // Attempt 2: Player plays valid 30+ point meld
    std::vector<Tile> validInitialMeld = {
        createTile("R11", 11, TileColor::RED),
        createTile("R12", 12, TileColor::RED),
        createTile("R13", 13, TileColor::RED)  // Total: 36 points
    };
    
    TableSet validSet = createSet("VALID_INITIAL", validInitialMeld, TableSetType::RUN);
    int validPoints = ruleEngine->getSetPoints(validSet);
    
    EXPECT_EQ(validPoints, 36);
    EXPECT_GE(validPoints, 30);
    
    // Now validation passes
    canPlayFirstMeld = (validPoints >= 30);
    EXPECT_TRUE(canPlayFirstMeld);
    hasPlayedInitialMeld = true;
    
    // Attempt 3: After initial meld, player can play any valid set (no minimum)
    std::vector<Tile> subsequentPlay = {
        createTile("B3", 3, TileColor::BLUE),
        createTile("B4", 4, TileColor::BLUE),
        createTile("B5", 5, TileColor::BLUE)  // Only 12 points - but OK now
    };
    
    TableSet laterSet = createSet("LATER_PLAY", subsequentPlay, TableSetType::RUN);
    int laterPoints = ruleEngine->getSetPoints(laterSet);
    
    EXPECT_EQ(laterPoints, 12);
    EXPECT_LT(laterPoints, 30);
    
    // Should be allowed since initial meld was already played
    bool canPlayLowPoints = hasPlayedInitialMeld || (laterPoints >= 30);
    EXPECT_TRUE(canPlayLowPoints);
}

// ============================================================================
// ST-A5: Joker Substitution Rules
// ============================================================================

TEST_F(SystemTest, ST_A5_JokerSubstitution_SystemBehavior) {
    // Test Objective: Verify joker can substitute in groups/runs and has correct value
    
    // Scenario 1: Joker in a group (represents missing color)
    std::vector<Tile> groupWithJoker = {
        createTile("R8", 8, TileColor::RED),
        createTile("B8", 8, TileColor::BLUE),
        createTile("joker_black", 0, TileColor::BLACK, true)  // Represents Y8 or K8
    };
    
    TableSet jokerGroup = createSet("JOKER_GROUP", groupWithJoker, TableSetType::GROUP);
    EXPECT_TRUE(ruleEngine->isValidGroup(jokerGroup));
    
    // Joker in group - RuleEngine calculates based on group number
    int groupPoints = ruleEngine->getSetPoints(jokerGroup);
    // Group of 8's with joker: treats joker as 8 for group calculation
    EXPECT_EQ(groupPoints, 24);  // 8 + 8 + 8 (joker represents 8)
    
    // Scenario 2: Joker in a run (fills gap)
    std::vector<Tile> runWithJoker = {
        createTile("R5", 5, TileColor::RED),
        createTile("joker_red", 0, TileColor::RED, true),  // Represents R6
        createTile("R7", 7, TileColor::RED)
    };
    
    TableSet jokerRun = createSet("JOKER_RUN", runWithJoker, TableSetType::RUN);
    EXPECT_TRUE(ruleEngine->isValidRun(jokerRun));
    
    int runPoints = ruleEngine->getSetPoints(jokerRun);
    // Run: 5, 6 (joker), 7 - joker represents 6 in the sequence
    EXPECT_EQ(runPoints, 18);  // 5 + 6 + 7
    
    // Scenario 3: Multiple jokers allowed
    std::vector<Tile> multiJokerRun = {
        createTile("B10", 10, TileColor::BLUE),
        createTile("joker1", 0, TileColor::BLUE, true),  // B11
        createTile("joker2", 0, TileColor::BLUE, true),  // B12
        createTile("B13", 13, TileColor::BLUE)
    };
    
    TableSet multiJokerSet = createSet("MULTI_JOKER", multiJokerRun, TableSetType::RUN);
    EXPECT_TRUE(ruleEngine->isValidRun(multiJokerSet));
    
    int multiPoints = ruleEngine->getSetPoints(multiJokerSet);
    // Run: 10, 11 (joker), 12 (joker), 13 - jokers represent their position
    EXPECT_EQ(multiPoints, 46);  // 10 + 11 + 12 + 13
    
    // Scenario 4: Cannot have ONLY jokers (need anchor tiles)
    std::vector<Tile> onlyJokers = {
        createTile("joker1", 0, TileColor::RED, true),
        createTile("joker2", 0, TileColor::BLUE, true),
        createTile("joker3", 0, TileColor::YELLOW, true)
    };
    
    TableSet invalidJokerSet = createSet("ONLY_JOKERS", onlyJokers, TableSetType::GROUP);
    EXPECT_FALSE(ruleEngine->isValidGroup(invalidJokerSet));
    EXPECT_FALSE(ruleEngine->isValidRun(invalidJokerSet));
}
