#include <gtest/gtest.h>
#include "common/tile.h"
#include <nlohmann/json.hpp>

using namespace rummikub::common;

// Test fixture for Tile tests
class TileTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Common setup for all tests
    }
};

// ============================================================================
// MT29 - Tile Default Constructor
// ============================================================================
TEST_F(TileTest, MT_29_DefaultConstructor) {
    Tile tile;
    EXPECT_EQ(tile.id, "");
    EXPECT_EQ(tile.number, 0);
    EXPECT_EQ(tile.color, TileColor::NONE);
    EXPECT_FALSE(tile.isRack);
    EXPECT_FALSE(tile.isJoker);
    EXPECT_EQ(tile.specialType, SpecialType::NONE);
    EXPECT_EQ(tile.value, 0);
}

// ============================================================================
// MT30 - Tile Parameterized Constructor
// ============================================================================
TEST_F(TileTest, MT_30_ParameterizedConstructor) {
    Tile tile("R5", 5, TileColor::RED, true, false, SpecialType::NONE, 5);
    
    EXPECT_EQ(tile.id, "R5");
    EXPECT_EQ(tile.number, 5);
    EXPECT_EQ(tile.color, TileColor::RED);
    EXPECT_TRUE(tile.isRack);
    EXPECT_FALSE(tile.isJoker);
    EXPECT_EQ(tile.specialType, SpecialType::NONE);
    EXPECT_EQ(tile.value, 5);
}

// ============================================================================
// MT31 - Joker Tile Behaviour
// ============================================================================
TEST_F(TileTest, MT_31_JokerTile) {
    Tile joker("joker_black", 0, TileColor::BLACK, false, true, SpecialType::NONE, 30);
    
    EXPECT_EQ(joker.id, "joker_black");
    EXPECT_EQ(joker.number, 0);
    EXPECT_TRUE(joker.isJoker);
    EXPECT_EQ(joker.value, 30);
}

// ============================================================================
// MT32 - Tile JSON Serialization
// ============================================================================
TEST_F(TileTest, MT_32_JsonSerialization) {
    Tile original("B7", 7, TileColor::BLUE, false, false, SpecialType::NONE, 7);
    
    nlohmann::json j = original;
    
    EXPECT_EQ(j["id"], "B7");
    EXPECT_EQ(j["number"], 7);
    EXPECT_EQ(j["color"], "BLUE");
    EXPECT_FALSE(j["isRack"]);
    EXPECT_FALSE(j["isJoker"]);
    EXPECT_EQ(j["specialType"], "NONE");
    EXPECT_EQ(j["value"], 7);
}

// ============================================================================
// MT33 - Tile JSON Deserialization
// ============================================================================
TEST_F(TileTest, MT_33_JsonDeserialization) {
    nlohmann::json j = {
        {"id", "Y10"},
        {"number", 10},
        {"color", "YELLOW"},
        {"isRack", true},
        {"isJoker", false},
        {"specialType", "NONE"},
        {"value", 10}
    };
    
    Tile tile = j.get<Tile>();
    
    EXPECT_EQ(tile.id, "Y10");
    EXPECT_EQ(tile.number, 10);
    EXPECT_EQ(tile.color, TileColor::YELLOW);
    EXPECT_TRUE(tile.isRack);
    EXPECT_FALSE(tile.isJoker);
    EXPECT_EQ(tile.value, 10);
}

// ============================================================================
// MT34 - Tile Equality Operator
// ============================================================================
TEST_F(TileTest, MT_34_EqualityOperator) {
    Tile tile1("R5", 5, TileColor::RED);
    Tile tile2("R5", 5, TileColor::RED);
    Tile tile3("B5", 5, TileColor::BLUE);
    
    EXPECT_TRUE(tile1 == tile2);
    EXPECT_FALSE(tile1 == tile3);
}

// ============================================================================
// MT35 - Tile Comparison Operator
// ============================================================================
TEST_F(TileTest, MT_35_ComparisonOperator) {
    Tile tile1("R5", 5, TileColor::RED);
    Tile tile2("B7", 7, TileColor::BLUE);
    
    EXPECT_TRUE(tile2 < tile1); // "B7" < "R5" lexicographically
}

// ============================================================================
// MT36 - All Tile Colors
// ============================================================================
TEST_F(TileTest, MT_36_AllColors) {
    Tile red("R1", 1, TileColor::RED);
    Tile blue("B1", 1, TileColor::BLUE);
    Tile yellow("Y1", 1, TileColor::YELLOW);
    Tile black("K1", 1, TileColor::BLACK);
    
    EXPECT_EQ(red.color, TileColor::RED);
    EXPECT_EQ(blue.color, TileColor::BLUE);
    EXPECT_EQ(yellow.color, TileColor::YELLOW);
    EXPECT_EQ(black.color, TileColor::BLACK);
}

// ============================================================================
// MT37 - Special Tile Types
// ============================================================================
TEST_F(TileTest, MT_37_SpecialTiles) {
    Tile lock("LOCK1", 0, TileColor::NONE, false, false, SpecialType::LOCK, 15);
    Tile bomb("BOMB1", 0, TileColor::NONE, false, false, SpecialType::BOMB, 15);
    Tile poison("POISON1", 0, TileColor::NONE, false, false, SpecialType::POISON, 15);
    
    EXPECT_EQ(lock.specialType, SpecialType::LOCK);
    EXPECT_EQ(bomb.specialType, SpecialType::BOMB);
    EXPECT_EQ(poison.specialType, SpecialType::POISON);
    EXPECT_EQ(lock.value, 15);
}

// ============================================================================
// MT38 - Tile JSON Round-Trip
// ============================================================================
TEST_F(TileTest, MT_38_JsonRoundTrip) {
    Tile original("joker_red", 0, TileColor::RED, true, true, SpecialType::NONE, 30);
    
    nlohmann::json j = original;
    Tile restored = j.get<Tile>();
    
    EXPECT_EQ(original.id, restored.id);
    EXPECT_EQ(original.number, restored.number);
    EXPECT_EQ(original.color, restored.color);
    EXPECT_EQ(original.isRack, restored.isRack);
    EXPECT_EQ(original.isJoker, restored.isJoker);
    EXPECT_EQ(original.specialType, restored.specialType);
    EXPECT_EQ(original.value, restored.value);
}

// ============================================================================
// MT52 - Tile Sorting by Number
// ============================================================================
TEST_F(TileTest, MT_52_NumberSort){
    Tile tile1("R3", 3, TileColor::RED);
    Tile tile2("B5", 5, TileColor::BLUE);
    Tile tile3("Y1", 1, TileColor::YELLOW);
    
    std::vector<Tile> tiles = {tile1, tile2, tile3};
    auto compareTiles = [](const Tile &a, const Tile &b) {
        if (a.number != b.number) return a.number < b.number;
        return a.id < b.id;
    };
    
    std::sort(tiles.begin(), tiles.end(), compareTiles);
    
    EXPECT_EQ(tiles[0].number, 1);
    EXPECT_EQ(tiles[1].number, 3);
    EXPECT_EQ(tiles[2].number, 5);
}

// ============================================================================
// MT53 - Tile Sorting by Color
// ============================================================================
TEST_F(TileTest, MT_53_ColorSort){
    Tile tile1("R3", 3, TileColor::RED);
    Tile tile2("B5", 5, TileColor::BLUE);
    Tile tile3("Y1", 1, TileColor::YELLOW);
    Tile tile4("K2", 2, TileColor::BLACK);
    
    std::vector<Tile> tiles = {tile1, tile2, tile3, tile4};
    auto colorOrder = [](TileColor color) {
        switch (color) {
            case TileColor::RED: return 0;
            case TileColor::BLUE: return 1;
            case TileColor::YELLOW: return 2;
            case TileColor::BLACK: return 3;
            default: return 4;
        }
    };
    
    auto compareTilesByColor = [&](const Tile &a, const Tile &b) {
        if (colorOrder(a.color) != colorOrder(b.color))
            return colorOrder(a.color) < colorOrder(b.color);
        return a.id < b.id;
    };
    
    std::sort(tiles.begin(), tiles.end(), compareTilesByColor);
    
    EXPECT_EQ(tiles[0].color, TileColor::RED);
    EXPECT_EQ(tiles[1].color, TileColor::BLUE);
    EXPECT_EQ(tiles[2].color, TileColor::YELLOW);
    EXPECT_EQ(tiles[3].color, TileColor::BLACK);
}