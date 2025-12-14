#include <gtest/gtest.h>
#include "server/turnSnapshot.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include <map>

using namespace rummikub::common;

/**
 * @brief Test fixture for TurnSnapshot and table resetting functionality
 * 
 * These tests verify that game state snapshots correctly capture and restore
 * the table state and player racks, which is critical for the undo/reset
 * functionality during gameplay.
 */
class SnapshotTest : public ::testing::Test {
protected:
    Tile createTile(const std::string& id, int number, TileColor color, bool isJoker = false) {
        int value = isJoker ? 30 : number;
        return Tile(id, number, color, false, isJoker, SpecialType::NONE, value);
    }
    
    TableSet createSet(const std::string& id, const std::vector<Tile>& tiles, 
                       TableSetType type = TableSetType::GROUP) {
        return TableSet(id, tiles, 0, type, TableSetEffect::NONE);
    }
};

// ============================================================================
// TURNSNAPSHOT CONSTRUCTION TESTS
// ============================================================================

// ============================================================================
// MT39 - TurnSnapshot Default Constructor
// ============================================================================
TEST_F(SnapshotTest, DefaultConstructor) {
    TurnSnapshot snapshot;
    
    EXPECT_EQ(snapshot.snapshotId, "");
    EXPECT_TRUE(snapshot.tableCopy.empty());
    EXPECT_TRUE(snapshot.playerRacksCopy.empty());
    // timestamp, currentPlayerId, turnNumber, roundNumber are uninitialized
}

// ============================================================================
// MT40 - TurnSnapshot Parameterized Constructor
// ============================================================================
TEST_F(SnapshotTest, ParameterizedConstructor) {
    // Create a simple table state
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("B5", 5, TileColor::BLUE),
        createTile("Y5", 5, TileColor::YELLOW)
    };
    TableSet set = createSet("SET1", tiles, TableSetType::GROUP);
    std::vector<TableSet> table = {set};
    
    // Create player racks
    std::map<int, std::vector<Tile>> racks;
    racks[1] = {createTile("R7", 7, TileColor::RED), createTile("B8", 8, TileColor::BLUE)};
    racks[2] = {createTile("Y9", 9, TileColor::YELLOW)};
    
    // Create snapshot
    TurnSnapshot snapshot("SNAP123", 1234567890L, table, racks, 1, 5, 1, {});
    
    EXPECT_EQ(snapshot.snapshotId, "SNAP123");
    EXPECT_EQ(snapshot.timestamp, 1234567890L);
    EXPECT_EQ(snapshot.tableCopy.size(), 1);
    EXPECT_EQ(snapshot.tableCopy[0].tiles.size(), 3);
    EXPECT_EQ(snapshot.playerRacksCopy.size(), 2);
    EXPECT_EQ(snapshot.playerRacksCopy[1].size(), 2);
    EXPECT_EQ(snapshot.playerRacksCopy[2].size(), 1);
    EXPECT_EQ(snapshot.currentPlayerId, 1);
    EXPECT_EQ(snapshot.turnNumber, 5);
    EXPECT_EQ(snapshot.roundNumber, 1);
}

// ============================================================================
// TABLE STATE SNAPSHOT TESTS
// ============================================================================

// ============================================================================
// MT41 - Capture Empty Table
// ============================================================================
TEST_F(SnapshotTest, CaptureEmptyTable) {
    std::vector<TableSet> emptyTable;
    std::map<int, std::vector<Tile>> racks;
    racks[1] = {createTile("R1", 1, TileColor::RED)};
    
    TurnSnapshot snapshot("EMPTY", time(nullptr), emptyTable, racks, 1, 0, 0, {});
    
    EXPECT_TRUE(snapshot.tableCopy.empty());
    EXPECT_EQ(snapshot.playerRacksCopy.size(), 1);
}

// ============================================================================
// MT42 - Capture Multiple Sets
// ============================================================================
TEST_F(SnapshotTest, CaptureMultipleSets) {
    std::vector<Tile> group1 = {
        createTile("R7", 7, TileColor::RED),
        createTile("B7", 7, TileColor::BLUE),
        createTile("Y7", 7, TileColor::YELLOW)
    };
    
    std::vector<Tile> run1 = {
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED),
        createTile("R12", 12, TileColor::RED)
    };
    
    std::vector<TableSet> table = {
        createSet("GROUP1", group1, TableSetType::GROUP),
        createSet("RUN1", run1, TableSetType::RUN)
    };
    
    std::map<int, std::vector<Tile>> racks;
    racks[1] = {createTile("K5", 5, TileColor::BLACK)};
    
    TurnSnapshot snapshot("MULTI", time(nullptr), table, racks, 1, 2, 1, {});
    
    EXPECT_EQ(snapshot.tableCopy.size(), 2);
    EXPECT_EQ(snapshot.tableCopy[0].type, TableSetType::GROUP);
    EXPECT_EQ(snapshot.tableCopy[1].type, TableSetType::RUN);
    EXPECT_EQ(snapshot.tableCopy[0].tiles.size(), 3);
    EXPECT_EQ(snapshot.tableCopy[1].tiles.size(), 3);
}

// ============================================================================
// MT43 - Capture Set with Joker
// ============================================================================
TEST_F(SnapshotTest, CaptureSetWithJoker) {
    std::vector<Tile> tiles = {
        createTile("R10", 10, TileColor::RED),
        createTile("B10", 10, TileColor::BLUE),
        createTile("joker_black", 0, TileColor::BLACK, true)
    };
    
    TableSet group = createSet("JOKER_GROUP", tiles, TableSetType::GROUP);
    std::vector<TableSet> table = {group};
    
    std::map<int, std::vector<Tile>> racks;
    racks[1] = {};
    
    TurnSnapshot snapshot("JOKER", time(nullptr), table, racks, 1, 1, 1, {});
    
    EXPECT_EQ(snapshot.tableCopy.size(), 1);
    EXPECT_EQ(snapshot.tableCopy[0].tiles.size(), 3);
    EXPECT_TRUE(snapshot.tableCopy[0].tiles[2].isJoker);
    EXPECT_EQ(snapshot.tableCopy[0].tiles[2].value, 30);
}

// ============================================================================
// PLAYER RACK SNAPSHOT TESTS
// ============================================================================

// ============================================================================
// MT44 - Capture Multiple Player Racks
// ============================================================================
TEST_F(SnapshotTest, CaptureMultiplePlayerRacks) {
    std::vector<TableSet> table;
    std::map<int, std::vector<Tile>> racks;
    
    // Player 1 rack
    racks[1] = {
        createTile("R1", 1, TileColor::RED),
        createTile("R2", 2, TileColor::RED),
        createTile("R3", 3, TileColor::RED)
    };
    
    // Player 2 rack
    racks[2] = {
        createTile("B5", 5, TileColor::BLUE),
        createTile("B6", 6, TileColor::BLUE)
    };
    
    // Player 3 rack (with joker)
    racks[3] = {
        createTile("joker_red", 0, TileColor::RED, true)
    };
    
    TurnSnapshot snapshot("RACKS", time(nullptr), table, racks, 1, 0, 1, {});
    
    EXPECT_EQ(snapshot.playerRacksCopy.size(), 3);
    EXPECT_EQ(snapshot.playerRacksCopy[1].size(), 3);
    EXPECT_EQ(snapshot.playerRacksCopy[2].size(), 2);
    EXPECT_EQ(snapshot.playerRacksCopy[3].size(), 1);
    EXPECT_TRUE(snapshot.playerRacksCopy[3][0].isJoker);
}

// ============================================================================
// MT45 - Capture Empty Rack
// ============================================================================
TEST_F(SnapshotTest, CaptureEmptyPlayerRack) {
    std::vector<TableSet> table;
    std::map<int, std::vector<Tile>> racks;
    
    // Player with empty rack
    racks[1] = {};
    
    TurnSnapshot snapshot("EMPTY_RACK", time(nullptr), table, racks, 1, 0, 1, {});
    
    EXPECT_EQ(snapshot.playerRacksCopy.size(), 1);
    EXPECT_TRUE(snapshot.playerRacksCopy[1].empty());
}

// ============================================================================
// SNAPSHOT RESTORE/RESET SIMULATION TESTS
// ============================================================================

// ============================================================================
// MT46 - Restore Table State
// ============================================================================
TEST_F(SnapshotTest, RestoreTableState) {
    // Create initial table state
    std::vector<Tile> initialGroup = {
        createTile("R5", 5, TileColor::RED),
        createTile("B5", 5, TileColor::BLUE),
        createTile("Y5", 5, TileColor::YELLOW)
    };
    
    std::vector<TableSet> initialTable = {
        createSet("INIT_SET", initialGroup, TableSetType::GROUP)
    };
    
    std::map<int, std::vector<Tile>> racks;
    racks[1] = {createTile("R7", 7, TileColor::RED)};
    
    // Create snapshot of initial state
    TurnSnapshot snapshot("RESTORE_TEST", time(nullptr), initialTable, racks, 1, 1, 1, {});
    
    // Simulate table modification
    std::vector<Tile> modifiedGroup = {
        createTile("R8", 8, TileColor::RED),
        createTile("B8", 8, TileColor::BLUE),
        createTile("Y8", 8, TileColor::YELLOW),
        createTile("K8", 8, TileColor::BLACK)
    };
    
    std::vector<TableSet> modifiedTable = {
        createSet("MOD_SET", modifiedGroup, TableSetType::GROUP)
    };
    
    // Verify table was modified (different content, not necessarily different size)
    EXPECT_EQ(modifiedTable.size(), 1);
    EXPECT_EQ(snapshot.tableCopy.size(), 1);
    EXPECT_NE(modifiedTable[0].tiles.size(), snapshot.tableCopy[0].tiles.size());
    
    // Simulate restore by copying snapshot data
    std::vector<TableSet> restoredTable = snapshot.tableCopy;
    
    // Verify restoration
    EXPECT_EQ(restoredTable.size(), initialTable.size());
    EXPECT_EQ(restoredTable[0].tiles.size(), 3);
    EXPECT_EQ(restoredTable[0].tiles[0].number, 5);
    EXPECT_EQ(restoredTable[0].id, "INIT_SET");
}

// ============================================================================
// MT47 - Restore Player Racks
// ============================================================================
TEST_F(SnapshotTest, RestorePlayerRacks) {
    std::vector<TableSet> table;
    
    // Create initial player racks
    std::map<int, std::vector<Tile>> initialRacks;
    initialRacks[1] = {
        createTile("R1", 1, TileColor::RED),
        createTile("R2", 2, TileColor::RED),
        createTile("R3", 3, TileColor::RED)
    };
    initialRacks[2] = {
        createTile("B7", 7, TileColor::BLUE)
    };
    
    // Create snapshot
    TurnSnapshot snapshot("RACK_RESTORE", time(nullptr), table, initialRacks, 1, 1, 1, {});
    
    // Simulate rack modification
    std::map<int, std::vector<Tile>> modifiedRacks;
    modifiedRacks[1] = {createTile("R1", 1, TileColor::RED)}; // Player 1 played tiles
    modifiedRacks[2] = {
        createTile("B7", 7, TileColor::BLUE),
        createTile("B8", 8, TileColor::BLUE)  // Player 2 drew a tile
    };
    
    // Verify racks were modified
    EXPECT_NE(modifiedRacks[1].size(), snapshot.playerRacksCopy[1].size());
    EXPECT_NE(modifiedRacks[2].size(), snapshot.playerRacksCopy[2].size());
    
    // Simulate restore
    std::map<int, std::vector<Tile>> restoredRacks = snapshot.playerRacksCopy;
    
    // Verify restoration
    EXPECT_EQ(restoredRacks[1].size(), 3);
    EXPECT_EQ(restoredRacks[2].size(), 1);
    EXPECT_EQ(restoredRacks[1][0].number, 1);
    EXPECT_EQ(restoredRacks[1][1].number, 2);
    EXPECT_EQ(restoredRacks[1][2].number, 3);
}

// ============================================================================
// MT48 - Restore Complete Game State
// ============================================================================
TEST_F(SnapshotTest, RestoreCompleteGameState) {
    // Create comprehensive initial state
    std::vector<Tile> group1 = {
        createTile("R7", 7, TileColor::RED),
        createTile("B7", 7, TileColor::BLUE),
        createTile("Y7", 7, TileColor::YELLOW)
    };
    
    std::vector<Tile> run1 = {
        createTile("K1", 1, TileColor::BLACK),
        createTile("K2", 2, TileColor::BLACK),
        createTile("K3", 3, TileColor::BLACK),
        createTile("K4", 4, TileColor::BLACK)
    };
    
    std::vector<TableSet> initialTable = {
        createSet("GROUP_7", group1, TableSetType::GROUP),
        createSet("RUN_K", run1, TableSetType::RUN)
    };
    
    std::map<int, std::vector<Tile>> initialRacks;
    initialRacks[1] = {
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED)
    };
    initialRacks[2] = {
        createTile("B12", 12, TileColor::BLUE),
        createTile("joker_black", 0, TileColor::BLACK, true)
    };
    
    // Create snapshot
    TurnSnapshot snapshot("COMPLETE", time(nullptr), initialTable, initialRacks, 1, 3, 1, {});
    
    // Simulate complex modifications
    std::vector<Tile> newRun = {
        createTile("R10", 10, TileColor::RED),
        createTile("R11", 11, TileColor::RED),
        createTile("R12", 12, TileColor::RED)
    };
    
    std::vector<TableSet> modifiedTable = {
        createSet("GROUP_7", group1, TableSetType::GROUP),
        createSet("RUN_K", run1, TableSetType::RUN),
        createSet("NEW_RUN", newRun, TableSetType::RUN)
    };
    
    std::map<int, std::vector<Tile>> modifiedRacks;
    modifiedRacks[1] = {}; // Player 1 played all tiles
    modifiedRacks[2] = initialRacks[2]; // Player 2 unchanged
    
    // Verify state was modified
    EXPECT_EQ(modifiedTable.size(), 3);
    EXPECT_TRUE(modifiedRacks[1].empty());
    
    // Simulate full restore
    std::vector<TableSet> restoredTable = snapshot.tableCopy;
    std::map<int, std::vector<Tile>> restoredRacks = snapshot.playerRacksCopy;
    int restoredPlayerId = snapshot.currentPlayerId;
    int restoredTurnNumber = snapshot.turnNumber;
    
    // Verify complete restoration
    EXPECT_EQ(restoredTable.size(), 2); // Back to 2 sets
    EXPECT_EQ(restoredTable[0].tiles.size(), 3);
    EXPECT_EQ(restoredTable[1].tiles.size(), 4);
    EXPECT_EQ(restoredRacks[1].size(), 2); // Player 1 rack restored
    EXPECT_EQ(restoredRacks[2].size(), 2); // Player 2 rack preserved
    EXPECT_TRUE(restoredRacks[2][1].isJoker); // Joker still there
    EXPECT_EQ(restoredPlayerId, 1);
    EXPECT_EQ(restoredTurnNumber, 3);
}

// ============================================================================
// EDGE CASE TESTS
// ============================================================================

// ============================================================================
// MT49 - Snapshot including Special Effects
// ============================================================================
TEST_F(SnapshotTest, SnapshotWithSpecialEffects) {
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("B5", 5, TileColor::BLUE),
        createTile("Y5", 5, TileColor::YELLOW)
    };
    
    TableSet lockedSet("LOCKED", tiles, 100, TableSetType::GROUP, TableSetEffect::LOCKED);
    TableSet poisonedSet("POISONED", tiles, 200, TableSetType::GROUP, TableSetEffect::POISONED);
    
    std::vector<TableSet> table = {lockedSet, poisonedSet};
    std::map<int, std::vector<Tile>> racks;
    racks[1] = {};
    
    TurnSnapshot snapshot("EFFECTS", time(nullptr), table, racks, 1, 1, 1, {});
    
    EXPECT_EQ(snapshot.tableCopy.size(), 2);
    EXPECT_EQ(snapshot.tableCopy[0].effect, TableSetEffect::LOCKED);
    EXPECT_EQ(snapshot.tableCopy[1].effect, TableSetEffect::POISONED);
    EXPECT_EQ(snapshot.tableCopy[0].position, 100);
    EXPECT_EQ(snapshot.tableCopy[1].position, 200);
}

// ============================================================================
// MT50 - Sequential Snapshots Maintain Independence
// ============================================================================
TEST_F(SnapshotTest, SequentialSnapshots) {
    std::vector<TableSet> table;
    std::map<int, std::vector<Tile>> racks;
    racks[1] = {createTile("R5", 5, TileColor::RED)};
    
    // Create multiple snapshots to simulate turn history
    TurnSnapshot snap1("TURN1", 1000, table, racks, 1, 1, 1, {});
    
    // Modify state
    racks[1].push_back(createTile("B6", 6, TileColor::BLUE));
    TurnSnapshot snap2("TURN2", 2000, table, racks, 1, 2, 1, {});
    
    // Modify again
    racks[1].push_back(createTile("Y7", 7, TileColor::YELLOW));
    TurnSnapshot snap3("TURN3", 3000, table, racks, 1, 3, 1, {});
    
    // Verify each snapshot is independent
    EXPECT_EQ(snap1.playerRacksCopy[1].size(), 1);
    EXPECT_EQ(snap2.playerRacksCopy[1].size(), 2);
    EXPECT_EQ(snap3.playerRacksCopy[1].size(), 3);
    EXPECT_EQ(snap1.turnNumber, 1);
    EXPECT_EQ(snap2.turnNumber, 2);
    EXPECT_EQ(snap3.turnNumber, 3);
}
