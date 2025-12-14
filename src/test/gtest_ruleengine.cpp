#include <gtest/gtest.h>
#include "server/ruleEngine.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include <nlohmann/json.hpp>
#include "server/lobby.h"

using namespace rummikub::common;

class RuleEngineTest : public ::testing::Test {
protected:
    std::unique_ptr<RuleEngine> engine;
    
    void SetUp() override {
        // Standard Rummikub rules: 30 points minimum meld
        engine = std::make_unique<RuleEngine>(30, false);
    }
    
    Tile createTile(const std::string& id, int number, TileColor color, bool isRack = false, bool isJoker = false) {
        int value = isJoker ? 30 : number;
        return Tile(id, number, color, isRack, isJoker, SpecialType::NONE, value);
    }
    
    TableSet createSet(const std::string& id, const std::vector<Tile>& tiles, 
                       TableSetType type = TableSetType::GROUP) {
        return TableSet(id, tiles, 0, type, TableSetEffect::NONE);
    }
};

// ============================================================================
// RUN VALIDATION TESTS
// ============================================================================

// ============================================================================
// ST02 - Valid run of three tiles
// ============================================================================
TEST_F(RuleEngineTest, ST_02_ValidRun_ThreeTiles) {
    std::vector<Tile> tiles = {
        createTile("R3", 3, TileColor::RED),
        createTile("R4", 4, TileColor::RED),
        createTile("R5", 5, TileColor::RED)
    };
    
    TableSet run = createSet("RUN1", tiles, TableSetType::RUN);
    EXPECT_TRUE(engine->isValidRun(run));
}

// ============================================================================
// ST03 - Long valid run
// ============================================================================
TEST_F(RuleEngineTest, ST_03_ValidRun_LongSequence) {
    std::vector<Tile> tiles = {
        createTile("B7", 7, TileColor::BLUE),
        createTile("B8", 8, TileColor::BLUE),
        createTile("B9", 9, TileColor::BLUE),
        createTile("B10", 10, TileColor::BLUE),
        createTile("B11", 11, TileColor::BLUE)
    };
    
    TableSet run = createSet("RUN2", tiles, TableSetType::RUN);
    EXPECT_TRUE(engine->isValidRun(run));
}

// ============================================================================
// ST04 - Run with a joker
// ============================================================================
TEST_F(RuleEngineTest, ST_04_ValidRun_WithJoker) {
    std::vector<Tile> tiles = {
        createTile("Y5", 5, TileColor::YELLOW),
        createTile("joker", 0, TileColor::BLACK, false, true), // represents 6
        createTile("Y7", 7, TileColor::YELLOW)
    };
    
    TableSet run = createSet("RUN3", tiles, TableSetType::RUN);
    EXPECT_TRUE(engine->isValidRun(run));
}

// ============================================================================
// ST05 - Run with multiple jokers
// ============================================================================
TEST_F(RuleEngineTest, ST_05_ValidRun_MultipleJokers) {
    std::vector<Tile> tiles = {
        createTile("K1", 1, TileColor::BLACK),
        createTile("joker1", 0, TileColor::BLACK, false, true), // represents 2
        createTile("joker2", 0, TileColor::RED, false, true),    // represents 3
        createTile("K4", 4, TileColor::BLACK)
    };
    
    TableSet run = createSet("RUN4", tiles, TableSetType::RUN);
    EXPECT_TRUE(engine->isValidRun(run));
}

// ============================================================================
// ST06 - Run with too few tiles
// ============================================================================
TEST_F(RuleEngineTest, ST_06_InvalidRun_TooFewTiles) {
    std::vector<Tile> tiles = {
        createTile("R1", 1, TileColor::RED),
        createTile("R2", 2, TileColor::RED)
    };
    
    TableSet run = createSet("RUN5", tiles, TableSetType::RUN);
    EXPECT_FALSE(engine->isValidRun(run));
}

// ============================================================================
// ST07 - Run with too many tiles
// ============================================================================
TEST_F(RuleEngineTest, ST_07_InvalidRun_TooManyTiles) {
    std::vector<Tile> tiles;
    for (int i = 1; i <= 14; ++i) {
        tiles.push_back(createTile("R" + std::to_string(i), i, TileColor::RED));
    }
    
    TableSet run = createSet("RUN6", tiles, TableSetType::RUN);
    EXPECT_FALSE(engine->isValidRun(run));
}

// ============================================================================
// ST08 - Non-consecutive run
// ============================================================================
TEST_F(RuleEngineTest, ST_08_InvalidRun_NotConsecutive) {
    std::vector<Tile> tiles = {
        createTile("B5", 5, TileColor::BLUE),
        createTile("B6", 6, TileColor::BLUE),
        createTile("B8", 8, TileColor::BLUE) // missing 7
    };
    
    TableSet run = createSet("RUN7", tiles, TableSetType::RUN);
    EXPECT_FALSE(engine->isValidRun(run));
}

// ============================================================================
// ST09 - Mixed-colour run
// ============================================================================
TEST_F(RuleEngineTest, ST_09_InvalidRun_MixedColors) {
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("B6", 6, TileColor::BLUE),
        createTile("R7", 7, TileColor::RED)
    };
    
    TableSet run = createSet("RUN8", tiles, TableSetType::RUN);
    EXPECT_FALSE(engine->isValidRun(run));
}

// ============================================================================
// ST10 - Run of only jokers
// ============================================================================
TEST_F(RuleEngineTest, ST_10_InvalidRun_OnlyJokers) {
    std::vector<Tile> tiles = {
        createTile("joker1", 0, TileColor::BLACK, false, true),
        createTile("joker2", 0, TileColor::RED, false, true),
        createTile("joker3", 0, TileColor::BLACK, false, true)
    };
    
    TableSet run = createSet("RUN9", tiles, TableSetType::RUN);
    EXPECT_FALSE(engine->isValidRun(run));
}

// ============================================================================
// GROUP VALIDATION TESTS
// ============================================================================

// ============================================================================
// ST11 - Valid group of three tiles
// ============================================================================
TEST_F(RuleEngineTest, ST_11_ValidGroup_ThreeTiles) {
    std::vector<Tile> tiles = {
        createTile("R7", 7, TileColor::RED),
        createTile("B7", 7, TileColor::BLUE),
        createTile("Y7", 7, TileColor::YELLOW)
    };
    
    TableSet group = createSet("GROUP1", tiles, TableSetType::GROUP);
    EXPECT_TRUE(engine->isValidGroup(group));
}

// ============================================================================
// ST12 - Valid group of four tiles
// ============================================================================
TEST_F(RuleEngineTest, ST_12_ValidGroup_FourTiles) {
    std::vector<Tile> tiles = {
        createTile("R10", 10, TileColor::RED),
        createTile("B10", 10, TileColor::BLUE),
        createTile("Y10", 10, TileColor::YELLOW),
        createTile("K10", 10, TileColor::BLACK)
    };
    
    TableSet group = createSet("GROUP2", tiles, TableSetType::GROUP);
    EXPECT_TRUE(engine->isValidGroup(group));
}

// ============================================================================
// ST13 - Valid group with a joker
// ============================================================================
TEST_F(RuleEngineTest, ST_13_ValidGroup_WithJoker) {
    std::vector<Tile> tiles = {
        createTile("R13", 13, TileColor::RED),
        createTile("B13", 13, TileColor::BLUE),
        createTile("joker", 0, TileColor::BLACK, false, true)
    };
    
    TableSet group = createSet("GROUP3", tiles, TableSetType::GROUP);
    EXPECT_TRUE(engine->isValidGroup(group));
}

// ============================================================================
// ST14 - Group with too few tiles
// ============================================================================
TEST_F(RuleEngineTest, ST_14_InvalidGroup_TooFewTiles) {
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("B5", 5, TileColor::BLUE)
    };
    
    TableSet group = createSet("GROUP4", tiles, TableSetType::GROUP);
    EXPECT_FALSE(engine->isValidGroup(group));
}

// ============================================================================
// ST15 - Group with too many tiles
// ============================================================================
TEST_F(RuleEngineTest, ST_15_InvalidGroup_TooManyTiles) {
    std::vector<Tile> tiles = {
        createTile("R8", 8, TileColor::RED),
        createTile("B8", 8, TileColor::BLUE),
        createTile("Y8", 8, TileColor::YELLOW),
        createTile("K8", 8, TileColor::BLACK),
        createTile("R8_2", 8, TileColor::RED) // 5th tile
    };
    
    TableSet group = createSet("GROUP5", tiles, TableSetType::GROUP);
    EXPECT_FALSE(engine->isValidGroup(group));
}

// ============================================================================
// ST16 - Group with different numbers
// ============================================================================
TEST_F(RuleEngineTest, ST_16_InvalidGroup_DifferentNumbers) {
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("B6", 6, TileColor::BLUE),
        createTile("Y7", 7, TileColor::YELLOW)
    };
    
    TableSet group = createSet("GROUP6", tiles, TableSetType::GROUP);
    EXPECT_FALSE(engine->isValidGroup(group));
}

// ============================================================================
// ST17 - Group with duplicate colour
// ============================================================================
TEST_F(RuleEngineTest, ST_17_InvalidGroup_DuplicateColor) {
    std::vector<Tile> tiles = {
        createTile("R9_1", 9, TileColor::RED),
        createTile("R9_2", 9, TileColor::RED),
        createTile("B9", 9, TileColor::BLUE)
    };
    
    TableSet group = createSet("GROUP7", tiles, TableSetType::GROUP);
    EXPECT_FALSE(engine->isValidGroup(group));
}

// ============================================================================
// ST18 - Group with only one non-joker
// ============================================================================
TEST_F(RuleEngineTest, ST_18_InvalidGroup_OnlyOneNonJoker) {
    std::vector<Tile> tiles = {
        createTile("R11", 11, TileColor::RED),
        createTile("joker1", 0, TileColor::BLACK, false, true),
        createTile("joker2", 0, TileColor::RED, false, true)
    };
    
    TableSet group = createSet("GROUP8", tiles, TableSetType::GROUP);
    EXPECT_FALSE(engine->isValidGroup(group));
}

// ============================================================================
// ST19 - Group of only jokers
// ============================================================================
TEST_F(RuleEngineTest, ST_19_InvalidGroup_OnlyJokers) {
    std::vector<Tile> tiles = {
        createTile("joker1", 0, TileColor::BLACK, false, true),
        createTile("joker2", 0, TileColor::RED, false, true),
        createTile("joker3", 0, TileColor::BLACK, false, true)
    };
    
    TableSet group = createSet("GROUP9", tiles, TableSetType::GROUP);
    EXPECT_FALSE(engine->isValidGroup(group));
}

// ============================================================================
// SET POINTS CALCULATION TESTS
// ============================================================================

// ============================================================================
// ST20 - Points of simple group
// ============================================================================
TEST_F(RuleEngineTest, ST_20_CalculateSetPoints_SimpleGroup) {
    std::vector<Tile> tiles = {
        createTile("R7", 7, TileColor::RED),
        createTile("B7", 7, TileColor::BLUE),
        createTile("Y7", 7, TileColor::YELLOW)
    };
    
    TableSet group = createSet("GROUP_PTS1", tiles, TableSetType::GROUP);
    EXPECT_EQ(engine->getSetPoints(group), 21); // 7 * 3
}

// ============================================================================
// ST21 - Points of group with joker
// ============================================================================
TEST_F(RuleEngineTest, ST_21_CalculateSetPoints_JokerGroup){
    std::vector<Tile> tiles = {
        createTile("R4", 4, TileColor::RED),
        createTile("B4", 4, TileColor::BLUE),
        createTile("Y4", 4, TileColor::YELLOW),
        createTile("joker", 0, TileColor::BLACK, false, true)
    };
    
    TableSet group = createSet("GROUP_PTS2", tiles, TableSetType::GROUP);
    EXPECT_EQ(engine->getSetPoints(group), 16); // 4 * 4
}

// ============================================================================
// ST22 - Points of simple run
// ============================================================================
TEST_F(RuleEngineTest, ST_22_CalculateSetPoints_SimpleRun) {
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("R6", 6, TileColor::RED),
        createTile("R7", 7, TileColor::RED)
    };
    
    TableSet run = createSet("RUN_PTS1", tiles, TableSetType::RUN);
    EXPECT_EQ(engine->getSetPoints(run), 18); // 5 + 6 + 7
}

// ============================================================================
// ST23 - Points of long run
// ============================================================================
TEST_F(RuleEngineTest, ST_23_CalculateSetPoints_LongRun) {
    std::vector<Tile> tiles = {
        createTile("B1", 1, TileColor::BLUE),
        createTile("B2", 2, TileColor::BLUE),
        createTile("B3", 3, TileColor::BLUE),
        createTile("B4", 4, TileColor::BLUE),
        createTile("B5", 5, TileColor::BLUE)
    };
    
    TableSet run = createSet("RUN_PTS2", tiles, TableSetType::RUN);
    EXPECT_EQ(engine->getSetPoints(run), 15); // 1+2+3+4+5
}

// ============================================================================
// ST23E - Points of high-value Run (extra test case, not found in testing schedule)
// ============================================================================
TEST_F(RuleEngineTest, ST_23E_CalculateSetPoints_RunWithJoker) {
    std::vector<Tile> tiles = {
        createTile("Y9", 9, TileColor::YELLOW),
        createTile("joker", 0, TileColor::BLACK, false, true), // represents 10
        createTile("Y11", 11, TileColor::YELLOW)
    };
    
    TableSet run = createSet("RUN_PTS3", tiles, TableSetType::RUN);
    EXPECT_EQ(engine->getSetPoints(run), 30); // 9 + 10 + 11
}

// ============================================================================
// ST24 - Points of high-value Group
// ============================================================================
TEST_F(RuleEngineTest, ST_24_CalculateSetPoints_HighValueGroup) {
    std::vector<Tile> tiles = {
        createTile("R13", 13, TileColor::RED),
        createTile("B13", 13, TileColor::BLUE),
        createTile("Y13", 13, TileColor::YELLOW),
        createTile("K13", 13, TileColor::BLACK)
    };
    
    TableSet group = createSet("GROUP_PTS2", tiles, TableSetType::GROUP);
    EXPECT_EQ(engine->getSetPoints(group), 52); // 13 * 4
}

// ============================================================================
// MINIMUM MELD TESTS
// ============================================================================

// ============================================================================
// ST25 - Standard minimum meld points
// ============================================================================
TEST_F(RuleEngineTest, ST_25_MinMeldPoints_Standard) {
    EXPECT_EQ(engine->getMinMeldPoints(), 30);
}

// ============================================================================
// ST26 - Custom minimum meld points
// ============================================================================
TEST_F(RuleEngineTest, ST_26_MinMeldPoints_Custom) {
    RuleEngine customEngine(50, false);
    EXPECT_EQ(customEngine.getMinMeldPoints(), 50);
}

// ============================================================================
// EXTREME MODE TESTS
// ============================================================================

// ============================================================================
// ST27 - Extreme mode disabled
// ============================================================================
TEST_F(RuleEngineTest, ST_27_ExtremeMode_Disabled) {
    RuleEngine normalEngine(30, false);
    // Extreme mode tests would go here once implemented
}

// ============================================================================
// ST28 - Extreme mode enabled
// ============================================================================
TEST_F(RuleEngineTest, ST_28_ExtremeMode_Enabled) {
    RuleEngine extremeEngine(30, true);
    // Extreme mode tests would go here once implemented
}

// ============================================================================
// EDGE CASES
// ============================================================================

// ============================================================================
// ST29 - Edge Case Minimum run
// ============================================================================
TEST_F(RuleEngineTest, ST_29_EdgeCase_MinimumRun) {
    std::vector<Tile> tiles = {
        createTile("R1", 1, TileColor::RED),
        createTile("R2", 2, TileColor::RED),
        createTile("R3", 3, TileColor::RED)
    };
    
    TableSet run = createSet("EDGE_RUN1", tiles, TableSetType::RUN);
    EXPECT_TRUE(engine->isValidRun(run));
}

// ============================================================================
// ST30 - Edge Case Maximum run
// ============================================================================
TEST_F(RuleEngineTest, ST_30_EdgeCase_MaximumRun) {
    std::vector<Tile> tiles;
    for (int i = 1; i <= 13; ++i) {
        tiles.push_back(createTile("Y" + std::to_string(i), i, TileColor::YELLOW));
    }
    
    TableSet run = createSet("EDGE_RUN2", tiles, TableSetType::RUN);
    EXPECT_TRUE(engine->isValidRun(run));
}

// ============================================================================
// ST31 - Edge Case High-number run
// ============================================================================
TEST_F(RuleEngineTest, ST_31_EdgeCase_HighNumbers) {
    std::vector<Tile> tiles = {
        createTile("K11", 11, TileColor::BLACK),
        createTile("K12", 12, TileColor::BLACK),
        createTile("K13", 13, TileColor::BLACK)
    };
    
    TableSet run = createSet("EDGE_RUN3", tiles, TableSetType::RUN);
    EXPECT_TRUE(engine->isValidRun(run));
}

// ============================================================================
// ST32 - Edge Case Empty set  
// ============================================================================
TEST_F(RuleEngineTest, ST_32_EdgeCase_EmptySet) {
    std::vector<Tile> tiles;
    
    TableSet empty = createSet("EMPTY", tiles, TableSetType::GROUP);
    EXPECT_FALSE(engine->isValidGroup(empty));
    EXPECT_FALSE(engine->isValidRun(empty));
}
