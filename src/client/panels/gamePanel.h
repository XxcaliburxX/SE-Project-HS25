#pragma once

#include <memory>
#include <vector>
#include <string>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <chrono>
#include <random>

#include "client/panels/panel.h"
#include "client/panels/button.h"
#include "common/customTypes.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include "common/message.h"
#include <SFML/Graphics.hpp>

/* Initial version of game panel for testing tile movement and grid system
 */

struct TilePos {
    int row;
    int col;
    rummikub::common::TileColor color;
};

struct TileShineState {
    bool active = false;
    float elapsed = 0.f;
    float duration = 1.f;
    std::uint64_t lastFrame = 0;
};

class GamePanel : public Panel {
    public:
        explicit GamePanel(UiController& uiController);
        ~GamePanel() override;

        struct AvatarInfo {
            int id = -1;
            std::string username;
            int rackCount = 0;
            std::string textureName = "avatar2.png";
            std::string avatarTexture = "avatar_0_100.png";
        };

        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
        void on_enter() override;
        void on_exit() override;

        void setCurrentTurn(int t) {currentTurn = t;}
        void setCurrentPlayerTurn(int id) {currentPlayerIdTurn = id;}

        void setTimerRemaining(float seconds);
        void setAvatars(const std::vector<AvatarInfo>& newAvatars, int localPlayerId);
        void updateAvatarRackCounts(const std::vector<std::pair<int, int>>& rackCounts);
        void setRackFromTiles(const std::vector<rummikub::common::Tile>& tiles);

        void setTableState(const std::vector<rummikub::common::TableSet>& newTable);

        void setServerPausedGame(bool paused);
        void setServerPauseCountdown(float seconds) {serverPauseCountdown = seconds;}
        bool isServerPausedGame() const {return serverPausedGame;}

        void triggerTableFlash(bool valid);

    private:
        std::unique_ptr<Button> returnButton;
        std::unique_ptr<Button> sortNumberButton;
        std::unique_ptr<Button> sortColorButton;
        std::unique_ptr<Button> endTurnButton;
        std::unique_ptr<Button> resetTableButton;
        std::unique_ptr<Button> resumeButton;
        std::unique_ptr<Button> leaveButton;
        std::unique_ptr<Button> chatButton;

        rummikub::common::GameStatePhase state = rummikub::common::GameStatePhase::LOBBY;

        std::vector<rummikub::common::TableSet> tableSets;
    
    public:
        std::vector<std::vector<std::optional<rummikub::common::Tile>>> rackTiles;

    private:
        int currentTurn = 1;
        int currentRound = 0;
        int currentPlayerIdTurn = -1;

        bool isPlayerTurn();

        bool serverPausedGame = false;
        float serverPauseCountdown = 0.f;

        bool pauseMenuOpen = false;
        void togglePauseMenu();
        void handlePauseMenuLeave();

        void onEndTurn();
        void onResetTable();
        void onTimerEnded();
        bool sentTimerEnded = false;

        void sendTableState();

        //void onEndGame();

        sf::FloatRect turnIndicator;
        void drawTurnIndicator(sf::RenderWindow& window);

        float timerRemaining = 0.f;
        sf::FloatRect timerIndicator;
        sf::Clock timerClock;
        bool timerRunning = false;
        bool lowTimerActive = false;
        bool blinkOn = false;
        float blinkTimer = 0.f;
        int lowTimerMusicId = -1;
        void drawTimerIndicator(sf::RenderWindow& window);
        void changeMusicVolumeTimer();

        int rackRows = 2;
        int rackCols = 10;
        sf::Vector2f rackPos;
        float rackMargin = 10.f;

        sf::Vector2f gridPos;
        sf::Vector2f gridSize;
        int cols = 16;
        int minCols = 16;
        int rackMinCols = 10;
        int rows = 6;

        // square slots
        float slotSize = 96.f;
        float minSlotSize = 48.f;

        // dynamic slots
        float slotPadding = 4.f;
        float slotWidth = slotSize;
        float slotHeight = slotSize;
        float tileScale = 1.f;

        float rackSlotPadding = 4.f;
        float rackSlotWidth = slotSize;
        float rackSlotHeight = slotSize;
        float rackTileScale = 1.f;

        bool moving = false;
        bool movingFromTable = false;
        int movingPrevRow = -1;
        int movingPrevCol = -1;
        bool movingFromRack = false;
        int movingPrevRackRow = -1;
        int movingPrevRackCol = -1;

        rummikub::common::Tile movingTile;
        std::optional<sf::Sprite> movingSprite;
        sf::Vector2f movingOffset;

        struct RowTs {
            std::string id;
            std::vector<rummikub::common::Tile> tiles;
            int startCol;
            int row;
        };

        std::vector<rummikub::common::Tile> buildTilePool();
        const sf::Texture* tileTexture(const UiController& ui, const rummikub::common::Tile& t);
        void dealInitialTiles(std::vector<rummikub::common::Tile>& tilePool, int n = 14);

        void computeDimensions();
        void computeRackDimensions();
        void computeRackPos();

        sf::Vector2i getSlot(const sf::Vector2f& p) const;
        sf::FloatRect slotBounds(int row, int col) const;
        sf::Vector2i getRackSlot(const sf::Vector2f& p) const;
        sf::FloatRect rackSlotBounds(int row, int col) const;
        float adjustTileScale(const sf::Texture* texture) const;
        float adjustRackTileScale(const sf::Texture* texture) const;

        void drawBackground(sf::RenderWindow& window);
        void drawGrid(sf::RenderWindow& window);
        void drawShockwave(sf::RenderWindow& window);
        void drawTable(sf::RenderWindow& window);
        void drawRack(sf::RenderWindow& window);
        void drawHighlight(sf::RenderWindow& window);
        void drawAvatars(sf::RenderWindow& window);
        void drawServerPausedGame(sf::RenderWindow& window);
        void drawPauseMenu(sf::RenderWindow& window);
        void drawTableFlash(sf::RenderWindow& window);

        std::vector<RowTs> buildRowTs(int row) const;
        void rebuildTable(int row, const std::vector<RowTs>& rowSets);

        int findTileSet(const std::vector<RowTs>& rowSets, int col) const;
        int findLeftSet(const std::vector<RowTs>& rowSets, int col) const;
        int findRightSet(const std::vector<RowTs>& rowSets, int col) const;
        void adjustRowTs(std::vector<RowTs>& rowSets) const;

        int getRowMaxCol(const std::vector<RowTs>& rowSets) const;

        void removeTile(int setIdx, int indexInTs);
        bool placeTile(int row, int col, const rummikub::common::Tile& tile);

        void removeRackTile(int row, int col);
        void placeRackTile(int row, int col, const rummikub::common::Tile& tile);

        void ensureSpace(int col);
        void shrinkSpace();

        void sortRackByNumber();
        void sortRackByColor();

        struct Shockwave {
            int originRow = 0;
            int originCol = 0;
            float speed = 10.f;
            float thickness = 0.6f;
            float fade = 1.f;
            float peakAlpha = 120.f;
            float maxRadius = 0.f;
            sf::Clock clock;
            sf::Color color = sf::Color::White;
        };

        std::vector<Shockwave> shockwaves;

        void createShockwave(int row, int col, rummikub::common::TileColor tileColor);

        std::vector<AvatarInfo> avatars;

        struct RackAnimationSlot {
            int row = 0;
            int col = 0;
            float start = 0.f;
        };

        bool rackAnimationActive = false;
        float rackAnimationElapsed = 0.f;
        float rackAnimationDuration = 0.f;
        float rackAnimationStagger = 0.f;
        float rackAnimationEndTime = 0.f;
        bool rackAnimationEnded = false;

        std::vector<RackAnimationSlot> rackAnimationSlots;
        std::unordered_map<int, float> rackAnimationStartTime;

        void startRackAnimation();
        float rackAnimationScale(int row, int col, float& out) const;
        bool rackAnimationHasSlot(int row, int col) const;
        void startRackAnimationForSlots(const std::vector<std::pair<int, int>>& slots);

        int animationSoundId = -1;
        std::unordered_set<int> animationSlotSoundPlayed;

        int gameMusicId = -1;
        std::vector<int> gameMusicPlaylist;
        std::size_t currentGameMusicIndex = 0;
        void playCurrentGameMusic();

        std::unordered_map<std::string, TilePos> computeTilePos();

        bool suppressShockwave = false;
        bool hadPreviousState = false;

        struct TableFlash {
            sf::Clock clock;
            sf::Color color;
            float duration = 0.5f;
            float peakAlpha = 180.f;
        };

        std::optional<TableFlash> validationTableFlash;


        std::unordered_map<std::string, TileShineState> tileShines;

        sf::RenderTexture shineRT;
        sf::Vector2u shineRTSize{0, 0};

        std::mt19937 shineRD{std::random_device{}()};
        std::uniform_real_distribution<float> dist01{0.f, 1.f};

        std::uint64_t shineFrameCounter = 0;

        void updateTileShines(float dt);
        void drawTileShine(sf::RenderWindow& window, const sf::Sprite& tileSprite, const std::string& tileId);
};