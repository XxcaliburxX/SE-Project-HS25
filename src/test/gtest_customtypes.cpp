#include <gtest/gtest.h>
#include "common/customTypes.h"
#include <nlohmann/json.hpp>
#include <thread>
#include <chrono>

using namespace rummikub::common;

// ============================================================================
// TILECOLOR TESTS
// ============================================================================

// ============================================================================
// MT01 - TileColor JSON Serialization
// ============================================================================
TEST(CustomTypesTest, MT_01_TileColor_JsonSerialization) {
    nlohmann::json j;
    
    j = TileColor::RED;
    EXPECT_EQ(j.get<std::string>(), "RED");
    
    j = TileColor::BLUE;
    EXPECT_EQ(j.get<std::string>(), "BLUE");
    
    j = TileColor::YELLOW;
    EXPECT_EQ(j.get<std::string>(), "YELLOW");
    
    j = TileColor::BLACK;
    EXPECT_EQ(j.get<std::string>(), "BLACK");
    
    j = TileColor::NONE;
    EXPECT_EQ(j.get<std::string>(), "NONE");
}

// ============================================================================
// MT02 - TileColor JSON Deserialization
// ============================================================================
TEST(CustomTypesTest, MT_02_TileColor_JsonDeserialization) {
    TileColor color;
    
    nlohmann::json j = "RED";
    j.get_to(color);
    EXPECT_EQ(color, TileColor::RED);
    
    j = "BLUE";
    j.get_to(color);
    EXPECT_EQ(color, TileColor::BLUE);
    
    j = "YELLOW";
    j.get_to(color);
    EXPECT_EQ(color, TileColor::YELLOW);
    
    j = "BLACK";
    j.get_to(color);
    EXPECT_EQ(color, TileColor::BLACK);
    
    j = "NONE";
    j.get_to(color);
    EXPECT_EQ(color, TileColor::NONE);
}

// ============================================================================
// MT03 - TileColor JSON Deserialization with Invalid String
// ============================================================================
TEST(CustomTypesTest, MT_03_TileColor_InvalidString) {
    TileColor color;
    nlohmann::json j = "INVALID";
    j.get_to(color);
    EXPECT_EQ(color, TileColor::NONE);
}

// ============================================================================
// TABLESETTYPE TESTS
// ============================================================================

// ============================================================================
// MT04 - TableSetType JSON Serialization
// ============================================================================
TEST(CustomTypesTest, MT_04_TableSetType_JsonSerialization) {
    nlohmann::json j;
    
    j = TableSetType::GROUP;
    EXPECT_EQ(j.get<std::string>(), "GROUP");
    
    j = TableSetType::RUN;
    EXPECT_EQ(j.get<std::string>(), "RUN");
}

// ============================================================================
// MT05 - TableSetType JSON Deserialization
// ============================================================================
TEST(CustomTypesTest, MT_05_TableSetType_JsonDeserialization) {
    TableSetType type;
    
    nlohmann::json j = "GROUP";
    j.get_to(type);
    EXPECT_EQ(type, TableSetType::GROUP);
    
    j = "RUN";
    j.get_to(type);
    EXPECT_EQ(type, TableSetType::RUN);
}

// ============================================================================
// TABLESETEFFECT TESTS
// ============================================================================

// ============================================================================
// MT06 - TableSetEffect JSON Serialization
// ============================================================================
TEST(CustomTypesTest, MT_06_TableSetEffect_JsonSerialization) {
    nlohmann::json j;
    
    j = TableSetEffect::LOCKED;
    EXPECT_EQ(j.get<std::string>(), "LOCKED");
    
    j = TableSetEffect::POISONED;
    EXPECT_EQ(j.get<std::string>(), "POISONED");
    
    j = TableSetEffect::NONE;
    EXPECT_EQ(j.get<std::string>(), "NONE");
}

// ============================================================================
// MT07 - TableSetEffect JSON Deserialization
// ============================================================================
TEST(CustomTypesTest, MT_07_TableSetEffect_JsonDeserialization) {
    TableSetEffect effect;
    
    nlohmann::json j = "LOCKED";
    j.get_to(effect);
    EXPECT_EQ(effect, TableSetEffect::LOCKED);
    
    j = "POISONED";
    j.get_to(effect);
    EXPECT_EQ(effect, TableSetEffect::POISONED);
    
    j = "NONE";
    j.get_to(effect);
    EXPECT_EQ(effect, TableSetEffect::NONE);
}

// ============================================================================
// SPECIALTYPE TESTS
// ============================================================================

// ============================================================================
// MT08 - SpecialType JSON Serialization
// ============================================================================
TEST(CustomTypesTest, MT_08_SpecialType_JsonSerialization) {
    nlohmann::json j;
    
    j = SpecialType::SUBJOKER;
    EXPECT_EQ(j.get<std::string>(), "SUBJOKER");
    
    j = SpecialType::LOCK;
    EXPECT_EQ(j.get<std::string>(), "LOCK");
    
    j = SpecialType::LOOP;
    EXPECT_EQ(j.get<std::string>(), "LOOP");
    
    j = SpecialType::GOLD;
    EXPECT_EQ(j.get<std::string>(), "GOLD");
    
    j = SpecialType::BOMB;
    EXPECT_EQ(j.get<std::string>(), "BOMB");
    
    j = SpecialType::POISON;
    EXPECT_EQ(j.get<std::string>(), "POISON");
    
    j = SpecialType::NONE;
    EXPECT_EQ(j.get<std::string>(), "NONE");
}

// ============================================================================
// MT09 - SpecialType JSON Deserialization
// ============================================================================
TEST(CustomTypesTest, MT_09_SpecialType_JsonDeserialization) {
    SpecialType type;
    
    nlohmann::json j = "SUBJOKER";
    j.get_to(type);
    EXPECT_EQ(type, SpecialType::SUBJOKER);
    
    j = "LOCK";
    j.get_to(type);
    EXPECT_EQ(type, SpecialType::LOCK);
    
    j = "LOOP";
    j.get_to(type);
    EXPECT_EQ(type, SpecialType::LOOP);
    
    j = "GOLD";
    j.get_to(type);
    EXPECT_EQ(type, SpecialType::GOLD);
    
    j = "BOMB";
    j.get_to(type);
    EXPECT_EQ(type, SpecialType::BOMB);
    
    j = "POISON";
    j.get_to(type);
    EXPECT_EQ(type, SpecialType::POISON);
    
    j = "NONE";
    j.get_to(type);
    EXPECT_EQ(type, SpecialType::NONE);
}

// ============================================================================
// GAMESTATEPHASE TESTS
// ============================================================================

// ============================================================================
// MT10 - GameStatePhase JSON Serialization
// ============================================================================
TEST(CustomTypesTest, MT_10_GameStatePhase_JsonSerialization) {
    nlohmann::json j;
    
    j = GameStatePhase::LOBBY;
    EXPECT_EQ(j.get<std::string>(), "LOBBY");
    
    j = GameStatePhase::RUNNING;
    EXPECT_EQ(j.get<std::string>(), "RUNNING");
    
    j = GameStatePhase::PAUSED;
    EXPECT_EQ(j.get<std::string>(), "PAUSED");
    
    j = GameStatePhase::FINISHED;
    EXPECT_EQ(j.get<std::string>(), "FINISHED");
}

// ============================================================================
// MT11 - GameStatePhase JSON Deserialization
// ============================================================================
TEST(CustomTypesTest, MT_11_GameStatePhase_JsonDeserialization) {
    GameStatePhase phase;
    
    nlohmann::json j = "LOBBY";
    j.get_to(phase);
    EXPECT_EQ(phase, GameStatePhase::LOBBY);
    
    j = "RUNNING";
    j.get_to(phase);
    EXPECT_EQ(phase, GameStatePhase::RUNNING);
    
    j = "PAUSED";
    j.get_to(phase);
    EXPECT_EQ(phase, GameStatePhase::PAUSED);
    
    j = "FINISHED";
    j.get_to(phase);
    EXPECT_EQ(phase, GameStatePhase::FINISHED);
}

// ============================================================================
// TIMESTAMP TESTS
// ============================================================================

// ============================================================================
// MT12 - Unix timestamp returns positive value
// ============================================================================
TEST(CustomTypesTest, MT_12_UnixTimestamp_ReturnsValue) {
    std::int64_t ts = unixTimestamp();
    EXPECT_GT(ts, 0);
}

// ============================================================================
// MT51 - Unix timestamp is monotonically increasing
// ============================================================================
TEST(CustomTypesTest, MT_51_UnixTimestamp_Increasing) {
    std::int64_t ts1 = unixTimestamp();
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    std::int64_t ts2 = unixTimestamp();
    EXPECT_GE(ts2, ts1);
}

// ============================================================================
// ROUND-TRIP CONVERSION TESTS
// ============================================================================

// ============================================================================
// MT13 - Round-trip conversion of all TileColor values
// ============================================================================
TEST(CustomTypesTest, MT_13_RoundTrip_AllTileColors) {
    std::vector<TileColor> colors = {
        TileColor::RED, TileColor::BLUE, TileColor::YELLOW, 
        TileColor::BLACK, TileColor::NONE
    };
    
    for (const auto& original : colors) {
        nlohmann::json j = original;
        TileColor restored = j.get<TileColor>();
        EXPECT_EQ(original, restored);
    }
}

// ============================================================================
// MT14 - Round-trip conversion of all SpecialType values
// ============================================================================
TEST(CustomTypesTest, MT_14_RoundTrip_AllSpecialTypes) {
    std::vector<SpecialType> types = {
        SpecialType::SUBJOKER, SpecialType::LOCK, SpecialType::LOOP,
        SpecialType::GOLD, SpecialType::BOMB, SpecialType::POISON,
        SpecialType::NONE
    };
    
    for (const auto& original : types) {
        nlohmann::json j = original;
        SpecialType restored = j.get<SpecialType>();
        EXPECT_EQ(original, restored);
    }
}

// ============================================================================
// MT15 - Round-trip conversion of all TableSetEffect values
// ============================================================================
TEST(CustomTypesTest, MT_15_RoundTrip_AllTableSetEffects) {
    std::vector<TableSetEffect> effects = {
        TableSetEffect::LOCKED, TableSetEffect::POISONED, TableSetEffect::NONE
    };
    
    for (const auto& original : effects) {
        nlohmann::json j = original;
        TableSetEffect restored = j.get<TableSetEffect>();
        EXPECT_EQ(original, restored);  
    }
}
