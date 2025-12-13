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

/**
* @file gamePanel.h
* @brief Header file for the GamePanel class
*/

/**
* @struct TilePos
* @brief Represents the position and color of a tile on the game board
*/
struct TilePos {
    int row;
    int col;
    rummikub::common::TileColor color;
};

/**
* @struct TileShineState
* @brief Represents the shine effect state for a tile
*/
struct TileShineState {
    bool active = false;
    float elapsed = 0.f;
    float duration = 1.f;
    std::uint64_t lastFrame = 0;
};

/**
* @class GamePanel
* @brief Represents the main game panel in the UI
*/
class GamePanel : public Panel {
    public:
        /// @brief Constructs a GamePanel object    
        explicit GamePanel(UiController& uiController);

        /// @brief Destructs the GamePanel object
        ~GamePanel() override;

        /**
        * @struct AvatarInfo
        * @brief Represents information about a player's avatar
        */
        struct AvatarInfo {
            int id = -1;
            std::string username;
            int rackCount = 0;
            std::string textureName = "avatar2.png";
            std::string avatarTexture = "avatar_0_100.png";
        };

        public:
            void setExtremePoints(int accumulated) {
                currentPlayerAccumulatedPoints = accumulated;
            }
            
            void setExtremeMode(bool extreme) {
                isExtremeMode = extreme;
            }


        /// @brief Updates the game panel state
        void tick() override;

        /// @brief Draws the game panel
        /// @param window The SFML render window
        void draw(sf::RenderWindow& window) override;

        /**
        * @brief Handles input events for the game panel
        * @param event The SFML event to handle
        * @param window The SFML render window
        */
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

        /// @brief Called when entering the game panel
        void on_enter() override;

        /// @brief Called when exiting the game panel
        void on_exit() override;

        /**
        * @brief Sets the current game state phase
        * @param newState The new game state phase
        */
        void setCurrentTurn(int t) {currentTurn = t;}

        /**
        * @brief Sets the current round number
        * @param r The new round number
        */
        void setCurrentPlayerTurn(int id) {currentPlayerIdTurn = id;}

        /**
        * @brief Sets the remaining time on the game timer
        * @param seconds The remaining time in seconds
        */
        void setTimerRemaining(float seconds);

        /**
        * @brief Sets the avatars for the players
        * @param newAvatars The new list of avatars
        * @param localPlayerId The ID of the local player
        */
        void setAvatars(const std::vector<AvatarInfo>& newAvatars, int localPlayerId);

        /**
        * @brief Updates the avatar rack counts
        * @param rackCounts A vector of pairs containing player ID and their rack count
        */
        void updateAvatarRackCounts(const std::vector<std::pair<int, int>>& rackCounts);

        /**
        * @brief Sets the player's rack tiles
        * @param tiles The new list of tiles for the player's rack
        */
        void setRackFromTiles(const std::vector<rummikub::common::Tile>& tiles);

        /**
        * @brief Sets the table state with new table sets
        * @param newTable The new list of table sets
        */
        void setTableState(const std::vector<rummikub::common::TableSet>& newTable);

        /**
        * @brief Sets the server paused game state
        * @param paused The new paused state
        */
        void setServerPausedGame(bool paused);

        /**
         * @brief Sets the server pause countdown timer
         * @param seconds The remaining seconds for the pause countdown
         */
        void setServerPauseCountdown(float seconds);

        /// @brief Checks if the server has paused the game
        /// @return True if the server has paused the game, false otherwise
        bool isServerPausedGame() const {return serverPausedGame;}

        /**
        * @brief Triggers a flash effect on the table to indicate validation result
        * @param valid True if the table state is valid, false otherwise
        */
        void triggerTableFlash(bool valid);

    private:
        /// @brief UI Buttons
        std::unique_ptr<Button> returnButton;
        std::unique_ptr<Button> sortNumberButton;
        std::unique_ptr<Button> sortColorButton;
        std::unique_ptr<Button> endTurnButton;
        std::unique_ptr<Button> resetTableButton;
        std::unique_ptr<Button> resumeButton;
        std::unique_ptr<Button> leaveButton;
        std::unique_ptr<Button> chatButton;

        /// @brief Current game state phase
        rummikub::common::GameStatePhase state = rummikub::common::GameStatePhase::LOBBY;

        /// @brief Table sets on the game board
        std::vector<rummikub::common::TableSet> tableSets;

    private:
        // Extreme mode counters
        int currentPlayerExtremePoints = 0;      // Running points for current turn
        int currentPlayerAccumulatedPoints = 0;  // Confirmed points from previous turns
        bool isExtremeMode = false;              // Is extreme mode enabled?

        // UI indicators for extreme points
        sf::RectangleShape extremePointsBox;     // Background box for counter
        sf::Vector2f extremePointsPos{1650.f, 300.f};  // Position next to timer

        // Text objects for display
        sf::Text extremePointsText;    // "Extreme: XX"
        sf::Text accumulatedText;      // "Accumulated: XXX"
        sf::Text runningText;          // "Running: XX"

    
    public:
        /// @brief Player's rack tiles
        std::vector<std::vector<std::optional<rummikub::common::Tile>>> rackTiles;

    private:
        /// @brief Current turn number
        int currentTurn = 1;

        /// @brief Current round number
        int currentRound = 0;

        /// @brief Current player ID whose turn it is
        int currentPlayerIdTurn = -1;

        /// @brief Indicates if it's the local player's turn
        /// @return True if it's the local player's turn, false otherwise
        bool isPlayerTurn();

        bool serverPausedGame = false;
        float serverPauseCountdown = 0.f;

        bool pauseMenuOpen = false;

        /// @brief Toggles the pause menu visibility
        void togglePauseMenu();

        /// @brief Handles the pause menu leave action
        void handlePauseMenuLeave();

        /// @brief Handles the end turn action
        void onEndTurn();
        /// @brief Handles the reset table action
        void onResetTable();
        /// @brief Handles the timer ended event
        void onTimerEnded();
        /// @brief Indicates if the timer ended event has been sent
        bool sentTimerEnded = false;

        /// @brief Sends the current table state to the server
        void sendTableState();

        //void onEndGame();

        /// @brief Turn indicator properties
        sf::FloatRect turnIndicator;

        /// @brief Draws the turn indicator
        void drawTurnIndicator(sf::RenderWindow& window);

        float timerRemaining = 0.f;
        sf::FloatRect timerIndicator;
        sf::Clock timerClock;
        bool timerRunning = false;
        bool lowTimerActive = false;
        bool blinkOn = false;
        float blinkTimer = 0.f;
        int lowTimerMusicId = -1;

        /// @brief Draws the timer indicator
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

        /**
        * @struct RowTs
        * @brief Represents a row of table sets on the game board
        */
        struct RowTs {
            std::string id;
            std::vector<rummikub::common::Tile> tiles;
            int startCol;
            int row;
        };

        /**
        * @struct TileShineState
        * @brief Represents the shine effect state for a tile
        * @return The shine scale factor for the tile
        */
        std::vector<rummikub::common::Tile> buildTilePool();

        /**
        * @brief Retrieves the texture for a given tile
        * @param ui The UI controller
        * @param t The tile to retrieve the texture for
        * @return A pointer to the texture of the tile
        */
        const sf::Texture* tileTexture(const UiController& ui, const rummikub::common::Tile& t);

        /**
        * @brief Deals initial tiles to the player's rack
        * @param tilePool The pool of available tiles
        * @param n The number of tiles to deal (default is 14)
        */
        void dealInitialTiles(std::vector<rummikub::common::Tile>& tilePool, int n = 14);

        /// @brief Computes the dimensions of the game grid
        void computeDimensions();

        /// @brief Computes the dimensions of the player's rack
        void computeRackDimensions();

        /// @brief Computes the position of the player's rack
        void computeRackPos();

        /**
        * @brief Gets the slot position for a given point on the grid
        * @param p The point to get the slot for
        * @return The row and column indices of the slot
        */
        sf::Vector2i getSlot(const sf::Vector2f& p) const;

        /**
        * @brief Gets the bounds of a slot at a given row and column
        * @param row The row index of the slot
        * @param col The column index of the slot
        * @return The bounding rectangle of the slot
        */
        sf::FloatRect slotBounds(int row, int col) const;

        /**
        * @brief Gets the rack slot position for a given point on the rack
        * @param p The point to get the rack slot for
        * @return The row and column indices of the rack slot
        */
        sf::Vector2i getRackSlot(const sf::Vector2f& p) const;

        /**
        * @brief Gets the bounds of a rack slot at a given row and column
        * @param row The row index of the rack slot
        * @param col The column index of the rack slot
        * @return The bounding rectangle of the rack slot
        */
        sf::FloatRect rackSlotBounds(int row, int col) const;

        /**
        * @brief Adjusts the tile scale based on the texture size
        * @param texture The texture of the tile
        * @return The adjusted tile scale factor
        */
        float adjustTileScale(const sf::Texture* texture) const;

        /**
        * @brief Adjusts the rack tile scale based on the texture size
        * @param texture The texture of the rack tile
        * @return The adjusted rack tile scale factor
        */
        float adjustRackTileScale(const sf::Texture* texture) const;

        /// @brief Draws the background of the game panel
        /// @param window The SFML render window
        void drawBackground(sf::RenderWindow& window);

        /// @brief Draws the grid of the game panel
        /// @param window The SFML render window
        void drawGrid(sf::RenderWindow& window);

        /// @brief Draws shockwave effects on the game panel
        /// @param window The SFML render window
        void drawShockwave(sf::RenderWindow& window);

        /// @brief Draws the table sets on the game panel
        /// @param window The SFML render window
        void drawTable(sf::RenderWindow& window);

        /// @brief Draws the player's rack on the game panel
        /// @param window The SFML render window
        void drawRack(sf::RenderWindow& window);

        /// @brief Draws the Highlight effect on the game panel
        /// @param window The SFML render window
        void drawHighlight(sf::RenderWindow& window);

        /// @brief Draws the player avatars on the game panel
        /// @param window The SFML render window
        void drawAvatars(sf::RenderWindow& window);

        /// @brief Draws the server paused game overlay
        /// @param window The SFML render window
        void drawServerPausedGame(sf::RenderWindow& window);

        /// @brief Draws the pause menu
        /// @param window The SFML render window
        void drawPauseMenu(sf::RenderWindow& window);

        /// @brief Draws the table validation flash effect
        /// @param window The SFML render window
        void drawTableFlash(sf::RenderWindow& window);

        /**
        * @brief Builds the row table sets for a given row
        * @param row The row index to build the table sets for
        * @return A vector of RowTs representing the table sets in the row
        */
        std::vector<RowTs> buildRowTs(int row) const;

        /**
        * @brief Rebuilds the table sets for a given row
        * @param row The row index to rebuild the table sets for
        * @param rowSets The new row table sets to set
        */
        void rebuildTable(int row, const std::vector<RowTs>& rowSets);

        /**
        * @brief Finds the table set index for a given column in a row
        * @param rowSets The row table sets to search through
        * @param col The column index to find the table set for
        * @return The index of the table set containing the column, or -1 if not found
        */
        int findTileSet(const std::vector<RowTs>& rowSets, int col) const;

        /**
        * @brief Finds the left adjacent table set for a given column in a row
        * @param rowSets The row table sets to search through
        * @param col The column index to find the left adjacent table set for
        * @return The index of the left adjacent table set, or -1 if not found
        */
        int findLeftSet(const std::vector<RowTs>& rowSets, int col) const;

        /**
        * @brief Finds the right adjacent table set for a given column in a row
        * @param rowSets The row table sets to search through
        * @param col The column index to find the right adjacent table set for
        * @return The index of the right adjacent table set, or -1 if not found
        */
        int findRightSet(const std::vector<RowTs>& rowSets, int col) const;

        /**
        * @brief Adjusts the row table sets to fit within the grid bounds
        * @param rowSets The row table sets to adjust
        */
        void adjustRowTs(std::vector<RowTs>& rowSets) const;

        /**
        * @brief Gets the maximum column index used in the row table sets
        * @param rowSets The row table sets to evaluate
        * @return The maximum column index used in the row table sets
        */
        int getRowMaxCol(const std::vector<RowTs>& rowSets) const;

        /**
        * @brief Places a tile into a table set at a specified index
        * @param setIdx The index of the table set to place the tile into
        * @param indexInTs The index within the table set to place the tile
        */
        void removeTile(int setIdx, int indexInTs);

        /**
        * @brief Places a tile on the game board at a specified row and column
        * @param row The row index to place the tile at
        * @param col The column index to place the tile at
        * @param tile The tile to place
        * @return True if the tile was placed successfully, false otherwise
        */
        bool placeTile(int row, int col, const rummikub::common::Tile& tile);

        /**
        * @brief Removes a tile from the player's rack at a specified row and column
        * @param row The row index of the rack tile to remove
        * @param col The column index of the rack tile to remove
        */
        void removeRackTile(int row, int col);

        /**
        * @brief Places a tile into the player's rack at a specified row and column
        * @param row The row index to place the rack tile at
        * @param col The column index to place the rack tile at
        * @param tile The tile to place in the rack
        */
        void placeRackTile(int row, int col, const rummikub::common::Tile& tile);

        /// @brief Ensures there is enough space in the grid for a specific column
        /// @param col The column index that needs to be accommodated
        void ensureSpace(int col);

        /// @brief Shrinks the grid space if there is excess unused space
        void shrinkSpace();

        /// @brief Sorts the player's rack tiles by number
        void sortRackByNumber();

        /// @brief Sorts the player's rack tiles by color
        void sortRackByColor();

        /**
        * @brief Converts a tile color to a corresponding shockwave color
        * @param c The tile color to convert
        * @return The corresponding shockwave color as an sf::Color
        */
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

        /**
        * @brief Creates a shockwave effect at a specified row and column with a given tile color
        * @param row The row index where the shockwave originates
        * @param col The column index where the shockwave originates
        * @param tileColor The color of the tile that triggered the shockwave
        */
        void createShockwave(int row, int col, rummikub::common::TileColor tileColor);

        std::vector<AvatarInfo> avatars;

        /**
        * @struct RackAnimationSlot
        * @brief Represents a slot in the rack animation
        */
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

        /// @brief Starts the rack animation
        void startRackAnimation();

        /**
        * @brief Gets the animation scale for a specific slot in the rack animation
        * @param row The row index of the slot
        * @param col The column index of the slot
        * @param out The output scale factor
        * @return The scale multiplier for the tile during animation
        */
        float rackAnimationScale(int row, int col, float& out) const;

        /**
        * @brief Checks if a specific slot is part of the rack animation
        * @param row The row index of the slot
        * @param col The column index of the slot
        * @return True if the slot is part of the rack animation, false otherwise
        */
        bool rackAnimationHasSlot(int row, int col) const; 

        /**
        * @brief Starts the rack animation for specific slots
        * @param slots A vector of pairs representing the row and column indices of the slots to
        */
        void startRackAnimationForSlots(const std::vector<std::pair<int, int>>& slots);

        int animationSoundId = -1;
        std::unordered_set<int> animationSlotSoundPlayed;

        int gameMusicId = -1;
        std::vector<int> gameMusicPlaylist;
        std::size_t currentGameMusicIndex = 0;

        /// @brief Plays the current game music track
        void playCurrentGameMusic();

        /**
        * @brief Computes the positions of all tiles on the game board
        * @return A map of tile IDs to their positions on the board
        */
        std::unordered_map<std::string, TilePos> computeTilePos();

        bool suppressShockwave = false;
        bool hadPreviousState = false;

        /**
        * @struct TableFlash
        * @brief Represents a flash effect on the table to indicate validation result
        */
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

        /**
        * @brief Updates the shine effects for tiles
        * @param dt The delta time since the last update
        */
        void updateTileShines(float dt);

        /**
        * @brief Draws the shine effect for a specific tile
        * @param window The SFML render window
        * @param tileSprite The sprite of the tile to draw the shine on
        */
        void drawTileShine(sf::RenderWindow& window, const sf::Sprite& tileSprite, const std::string& tileId);
};