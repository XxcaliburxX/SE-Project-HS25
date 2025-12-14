#include <gtest/gtest.h>
#include "common/tableSet.h"
#include "common/tile.h"
#include <nlohmann/json.hpp>

using namespace rummikub::common;

class TableSetTest : public ::testing::Test {
protected:
    Tile createTile(const std::string& id, int number, TileColor color, bool isJoker = false) {
        return Tile(id, number, color, false, isJoker, SpecialType::NONE, isJoker ? 30 : number);
    }
};

// ============================================================================
// MT16 - TableSet Default Constructor
// ============================================================================
TEST_F(TableSetTest, MT_16_DefaultConstructor) {
    TableSet set;
    
    EXPECT_EQ(set.id, "");
    EXPECT_TRUE(set.tiles.empty());
    EXPECT_EQ(set.position, 0);
    EXPECT_EQ(set.type, TableSetType::GROUP);
    EXPECT_EQ(set.effect, TableSetEffect::NONE);
    EXPECT_EQ(set.size(), 0);
}

// ============================================================================
// MT17 - TableSet Parameterized Constructor
// ============================================================================
TEST_F(TableSetTest, MT_17_ParameterizedConstructor) {
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("B5", 5, TileColor::BLUE),
        createTile("Y5", 5, TileColor::YELLOW)
    };
    
    TableSet set("SET1", tiles, 100, TableSetType::GROUP, TableSetEffect::NONE);
    
    EXPECT_EQ(set.id, "SET1");
    EXPECT_EQ(set.tiles.size(), 3);
    EXPECT_EQ(set.position, 100);
    EXPECT_EQ(set.type, TableSetType::GROUP);
    EXPECT_EQ(set.effect, TableSetEffect::NONE);
    EXPECT_EQ(set.size(), 3);
}

// ============================================================================
// MT18 - Valid Group Structure
// ============================================================================
TEST_F(TableSetTest, MT_18_ValidGroup) {
    std::vector<Tile> tiles = {
        createTile("R7", 7, TileColor::RED),
        createTile("B7", 7, TileColor::BLUE),
        createTile("K7", 7, TileColor::BLACK)
    };
    
    TableSet group("GROUP1", tiles, 0, TableSetType::GROUP, TableSetEffect::NONE);
    
    EXPECT_EQ(group.type, TableSetType::GROUP);
    EXPECT_EQ(group.size(), 3);
    
    // All tiles should have same number
    for (const auto& tile : group.tiles) {
        EXPECT_EQ(tile.number, 7);
    }
}

// ============================================================================
// MT19 - Valid Run Structure
// ============================================================================
TEST_F(TableSetTest, MT_19_ValidRun) {
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("R6", 6, TileColor::RED),
        createTile("R7", 7, TileColor::RED),
        createTile("R8", 8, TileColor::RED)
    };
    
    TableSet run("RUN1", tiles, 200, TableSetType::RUN, TableSetEffect::NONE);
    
    EXPECT_EQ(run.type, TableSetType::RUN);
    EXPECT_EQ(run.size(), 4);
    EXPECT_EQ(run.position, 200);
    
    // All tiles should have same color
    for (const auto& tile : run.tiles) {
        EXPECT_EQ(tile.color, TileColor::RED);
    }
}

// ============================================================================
// MT20 - Group with Joker
// ============================================================================
TEST_F(TableSetTest, MT_20_GroupWithJoker) {
    std::vector<Tile> tiles = {
        createTile("R10", 10, TileColor::RED),
        createTile("B10", 10, TileColor::BLUE),
        createTile("joker_black", 0, TileColor::BLACK, true)
    };
    
    TableSet group("GROUP_JOKER", tiles, 0, TableSetType::GROUP, TableSetEffect::NONE);
    
    EXPECT_EQ(group.size(), 3);
    EXPECT_TRUE(group.tiles[2].isJoker);
}

// ============================================================================
// MT21 - Run with Joker
// ============================================================================
TEST_F(TableSetTest, MT_21_RunWithJoker) {
    std::vector<Tile> tiles = {
        createTile("B3", 3, TileColor::BLUE),
        createTile("joker_red", 0, TileColor::RED, true),
        createTile("B5", 5, TileColor::BLUE)
    };
    
    TableSet run("RUN_JOKER", tiles, 0, TableSetType::RUN, TableSetEffect::NONE);
    
    EXPECT_EQ(run.size(), 3);
    EXPECT_TRUE(run.tiles[1].isJoker);
}

// ============================================================================
// MT22 - TableSet JSON Serialization
// ============================================================================
TEST_F(TableSetTest, MT_22_JsonSerialization) {
    std::vector<Tile> tiles = {
        createTile("R5", 5, TileColor::RED),
        createTile("R6", 6, TileColor::RED),
        createTile("R7", 7, TileColor::RED)
    };
    
    TableSet original("RUN123", tiles, 300, TableSetType::RUN, TableSetEffect::LOCKED);
    
    nlohmann::json j = original;
    
    EXPECT_EQ(j["id"], "RUN123");
    EXPECT_EQ(j["position"], 300);
    EXPECT_EQ(j["type"], "RUN");
    EXPECT_EQ(j["effect"], "LOCKED");
    EXPECT_EQ(j["tiles"].size(), 3);
}

// ============================================================================
// MT23 - TableSet JSON Deserialization
// ============================================================================
TEST_F(TableSetTest, MT_23_JsonDeserialization) {
    nlohmann::json j = {
        {"id", "GROUP456"},
        {"tiles", nlohmann::json::array({
            {{"id", "R8"}, {"number", 8}, {"color", "RED"}, {"isRack", false}, 
             {"isJoker", false}, {"specialType", "NONE"}, {"value", 8}},
            {{"id", "B8"}, {"number", 8}, {"color", "BLUE"}, {"isRack", false}, 
             {"isJoker", false}, {"specialType", "NONE"}, {"value", 8}},
            {{"id", "Y8"}, {"number", 8}, {"color", "YELLOW"}, {"isRack", false}, 
             {"isJoker", false}, {"specialType", "NONE"}, {"value", 8}}
        })},
        {"position", 500},
        {"type", "GROUP"},
        {"effect", "POISONED"}
    };
    
    TableSet set = j.get<TableSet>();
    
    EXPECT_EQ(set.id, "GROUP456");
    EXPECT_EQ(set.size(), 3);
    EXPECT_EQ(set.position, 500);
    EXPECT_EQ(set.type, TableSetType::GROUP);
    EXPECT_EQ(set.effect, TableSetEffect::POISONED);
}

// ============================================================================
// MT24 - has_same_tiles Comparison
// ============================================================================
TEST_F(TableSetTest, MT_24_HasSameTiles) {
    std::vector<Tile> tiles1 = {
        createTile("R5", 5, TileColor::RED),
        createTile("B5", 5, TileColor::BLUE),
        createTile("Y5", 5, TileColor::YELLOW)
    };
    
    std::vector<Tile> tiles2 = {
        createTile("B5", 5, TileColor::BLUE),
        createTile("Y5", 5, TileColor::YELLOW),
        createTile("R5", 5, TileColor::RED)
    };
    
    std::vector<Tile> tiles3 = {
        createTile("R5", 5, TileColor::RED),
        createTile("B5", 5, TileColor::BLUE),
        createTile("K5", 5, TileColor::BLACK)
    };
    
    TableSet set1("SET1", tiles1, 0, TableSetType::GROUP, TableSetEffect::NONE);
    TableSet set2("SET2", tiles2, 0, TableSetType::GROUP, TableSetEffect::NONE);
    TableSet set3("SET3", tiles3, 0, TableSetType::GROUP, TableSetEffect::NONE);
    
    EXPECT_TRUE(has_same_tiles(set1, set2));  // Same tiles, different order
    EXPECT_FALSE(has_same_tiles(set1, set3)); // Different tiles
}

// ============================================================================
// MT25 - TableSet Special Effects
// ============================================================================
TEST_F(TableSetTest, MT_25_SpecialEffects) {
    std::vector<Tile> tiles = {
        createTile("R1", 1, TileColor::RED),
        createTile("R2", 2, TileColor::RED),
        createTile("R3", 3, TileColor::RED)
    };
    
    TableSet locked("LOCKED", tiles, 0, TableSetType::RUN, TableSetEffect::LOCKED);
    TableSet poisoned("POISONED", tiles, 0, TableSetType::RUN, TableSetEffect::POISONED);
    TableSet normal("NORMAL", tiles, 0, TableSetType::RUN, TableSetEffect::NONE);
    
    EXPECT_EQ(locked.effect, TableSetEffect::LOCKED);
    EXPECT_EQ(poisoned.effect, TableSetEffect::POISONED);
    EXPECT_EQ(normal.effect, TableSetEffect::NONE);
}

// ============================================================================
// MT26 - Empty TableSet
// ============================================================================
TEST_F(TableSetTest, MT_26_EmptySet) {
    std::vector<Tile> tiles;
    TableSet empty("EMPTY", tiles, 0, TableSetType::GROUP, TableSetEffect::NONE);
    
    EXPECT_EQ(empty.size(), 0);
    EXPECT_TRUE(empty.tiles.empty());
}

// ============================================================================
// MT27 - Large Run TableSet
// ============================================================================
TEST_F(TableSetTest, MT_27_LargeRun) {
    std::vector<Tile> tiles;
    for (int i = 1; i <= 13; ++i) {
        tiles.push_back(createTile("R" + std::to_string(i), i, TileColor::RED));
    }
    
    TableSet longRun("LONG_RUN", tiles, 0, TableSetType::RUN, TableSetEffect::NONE);
    
    EXPECT_EQ(longRun.size(), 13);
    EXPECT_EQ(longRun.tiles[0].number, 1);
    EXPECT_EQ(longRun.tiles[12].number, 13);
}

// ============================================================================
// MT28 - TableSet JSON Round-Trip
// ============================================================================
TEST_F(TableSetTest, MT_28_JsonRoundTrip) {
    std::vector<Tile> tiles = {
        createTile("K11", 11, TileColor::BLACK),
        createTile("K12", 12, TileColor::BLACK),
        createTile("K13", 13, TileColor::BLACK)
    };
    
    TableSet original("ROUNDTRIP", tiles, 999, TableSetType::RUN, TableSetEffect::LOCKED);
    
    nlohmann::json j = original;
    TableSet restored = j.get<TableSet>();
    
    EXPECT_EQ(original.id, restored.id);
    EXPECT_EQ(original.size(), restored.size());
    EXPECT_EQ(original.position, restored.position);
    EXPECT_EQ(original.type, restored.type);
    EXPECT_EQ(original.effect, restored.effect);
}
