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

/**
* @class DebugGamePanel
* @brief A panel for debugging the game, allowing tile movement and grid testing
*/

class DebugGamePanel : public Panel {
    public:
        /**
        * @brief Constructor for DebugGamePanel
        * @param uiController Reference to the UI controller
        */
        explicit DebugGamePanel(UiController& uiController);

        /// @brief Destructor for DebugGamePanel
        ~DebugGamePanel() override;

        /// @brief Update the panel state
        void tick() override;

        /**
        * @brief Draw the panel contents
        * @param window The render window to draw on
        */
        void draw(sf::RenderWindow& window) override;

        /**
        * @brief Handle input events
        * @param event The input event to handle
        * @param window The render window
        */
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

        /// @brief Called when entering the panel
        void on_enter() override;

        /// @brief Called when exiting the panel
        void on_exit() override;

        /**
        * @brief Set the current turn number
        * @param t The turn number
        */
        void setCurrentTurn(int t) {currentTurn = t;}

        /**
        * @brief Set the current player number
        * @param id The player number
        */
        void setCurrentPlayerTurn(int id) {currentPlayerIdTurn = id;}

        /// @brief Set the current game state
        /// @param paused The game state phase, true if paused, false otherwise
        void setServerPausedGame(bool paused);

        /// @brief Check if the server has paused the game
        /// @return True if the server has paused the game, false otherwise
        bool isServerPausedGame() const {return serverPausedGame;}

        /**
        * @brief Append a chat message to the chat panel
        * @param sender The sender of the message
        * @param text The message text
        * @param self True if the message is from the player themselves
        */
        void appendChatMessage(const std::string& sender, const std::string& text, bool self = false);

    private:
        /// @brief Buttons for various actions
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

        /// @brief Table sets representing the current state of the game table
        std::vector<rummikub::common::TableSet> tableSets;

        /// @brief Rack tiles for each player
        std::vector<std::vector<std::optional<rummikub::common::Tile>>> rackTiles;

        /// @brief Current turn and round information
        int currentTurn = 1;
        int currentRound = 0;
        int currentPlayerIdTurn = -1;

        /// @brief Check if it is the player's turn
        bool isPlayerTurn();

        /// @brief Whether the server has paused the game
        bool serverPausedGame = false;

        /// @brief Whether the pause menu is open
        bool pauseMenuOpen = false;

        /// @brief Toggle the pause menu visibility
        void togglePauseMenu();

        /// @brief Handle leave button click in pause menu
        void handlePauseMenuLeave();

        /// @brief Handle resume button click in pause menu
        void onEndTurn();

        /// @brief Handle reset table button click
        void onResetTable();

        /// @brief Handle timer ended event
        void onTimerEnded();

        /// @brief Whether the timer ended event has been sent
        bool sentTimerEnded = false;

        /// @brief Send the current table state to the server
        void sendTableState();

        // TODO: add after game class is done
        /// @brief Handle end game event
        void onEndGame();

        /// @brief Current turn indicator
        sf::FloatRect turnIndicator;

        /// @brief Draw the turn indicator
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
        /// @brief Size of each tile slot
        float slotSize = 96.f;
        float minSlotSize = 48.f;

        // dynamic slots
        /// @brief Dynamic Tile slot parameters
        float slotPadding = 4.f;
        float slotWidth = slotSize;
        float slotHeight = slotSize;
        float tileScale = 1.f;

        /// @brief Dynamic Rack slot parameters
        float rackSlotPadding = 4.f;
        float rackSlotWidth = slotSize;
        float rackSlotHeight = slotSize;
        float rackTileScale = 1.f;

        /// @brief Moving tile state parameters
        bool moving = false;
        bool movingFromTable = false;
        int movingPrevRow = -1;
        int movingPrevCol = -1;
        bool movingFromRack = false;
        int movingPrevRackRow = -1;
        int movingPrevRackCol = -1;

        /// @brief Moving tile state parameters
        rummikub::common::Tile movingTile;
        std::optional<sf::Sprite> movingSprite;
        sf::Vector2f movingOffset;

        /// @struct RowTs
        /// @brief Structure representing a row of table sets
        struct RowTs {
            std::string id;
            std::vector<rummikub::common::Tile> tiles;
            int startCol;
            int row;
        };

        /// @brief Build the initial tile pool
        std::vector<rummikub::common::Tile> buildTilePool();

        /**
        * @brief Get the texture for a given tile
        * @param ui Reference to the UI controller
        * @param t The tile to get the texture for
        * @return Pointer to the tile texture
        */
        const sf::Texture* tileTexture(const UiController& ui, const rummikub::common::Tile& t);

        /**
        * @brief Deal initial tiles to the player's rack
        * @param tilePool The pool of tiles to deal from
        * @param n The number of tiles to deal (default is 14)
        */
        void dealInitialTiles(std::vector<rummikub::common::Tile>& tilePool, int n = 14);

        /// @brief Compute dimensions for grid and slots
        void computeDimensions();

        /// @brief Compute dimensions for rack slots
        void computeRackDimensions();

        /// @brief Compute position for grid
        void computeRackPos();

        /// @brief Get the slot indices for a given position
        /// @param p The position to check
        /// @return The row and column indices of the slot
        sf::Vector2i getSlot(const sf::Vector2f& p) const;

        /// @brief Get the bounds of a specific slot
        /// @param row The row index
        /// @param col The column index
        /// @return The bounding rectangle of the slot
        sf::FloatRect slotBounds(int row, int col) const;

        /// @brief Get the rack slot indices for a given position
        /// @param p The position to check
        /// @return The row and column indices of the rack slot
        sf::Vector2i getRackSlot(const sf::Vector2f& p) const;

        /// @brief Get the bounds of a specific rack slot
        /// @param row The row index
        /// @param col The column index
        /// @return The bounding rectangle of the rack slot
        sf::FloatRect rackSlotBounds(int row, int col) const;

        /// @brief Adjust the tile scale based on texture size
        /// @param texture The texture of the tile
        /// @return The adjusted scale factor
        float adjustTileScale(const sf::Texture* texture) const;

        /// @brief Adjust the rack tile scale based on texture size
        /// @param texture The texture of the tile
        /// @return The adjusted scale factor
        float adjustRackTileScale(const sf::Texture* texture) const;

        /// @brief Draw the background of the panel
        /// @param window The render window to draw on
        void drawBackground(sf::RenderWindow& window);

        /// @brief Draw the grid of tiles
        /// @param window The render window to draw on
        void drawGrid(sf::RenderWindow& window);

        /// @brief Draw shockwave effects
        /// @param window The render window to draw on
        void drawShockwave(sf::RenderWindow& window);

        /// @brief Draw the game table
        /// @param window The render window to draw on
        void drawTable(sf::RenderWindow& window);

        /// @brief Draw the player's rack
        /// @param window The render window to draw on
        void drawRack(sf::RenderWindow& window);

        /// @brief Draw highlighted slots
        /// @param window The render window to draw on
        void drawHighlight(sf::RenderWindow& window);

        /// @brief Draw player avatars
        /// @param window The render window to draw on
        void drawAvatars(sf::RenderWindow& window);

        /// @brief Draw the game state when paused by the server
        /// @param window The render window to draw on
        void drawServerPausedGame(sf::RenderWindow& window);

        /// @brief Draw the pause menu
        /// @param window The render window to draw on
        void drawPauseMenu(sf::RenderWindow& window);

        /// @brief Draw the chat panel
        /// @param window The render window to draw on
        void drawChat(sf::RenderWindow& window);

        /// @brief Draw notifications on the panel
        /// @param window The render window to draw on
        void drawNotification(sf::RenderWindow& window);

        /// @brief Build row table sets for a given row
        /// @param row The row index
        /// @return A vector of RowTs representing the row's table sets
        std::vector<RowTs> buildRowTs(int row) const;

        /// @brief Rebuild the table for a specific row
        /// @param row The row index
        /// @param rowSets The row table sets to use for rebuilding
        void rebuildTable(int row, const std::vector<RowTs>& rowSets);

        /// @brief Find the tile set index for a given column
        /// @param rowSets The row table sets
        /// @param col The column index
        /// @return The index of the tile set containing the column
        int findTileSet(const std::vector<RowTs>& rowSets, int col) const;

        /// @brief Find the left adjacent tile set index for a given column
        /// @param rowSets The row table sets
        /// @param col The column index
        /// @return The index of the left adjacent tile set
        int findLeftSet(const std::vector<RowTs>& rowSets, int col) const;

        /// @brief Find the right adjacent tile set index for a given column
        /// @param rowSets The row table sets
        /// @param col The column index
        /// @return The index of the right adjacent tile set
        int findRightSet(const std::vector<RowTs>& rowSets, int col) const;

        /// @brief Adjust the starting columns of row table sets
        /// @param rowSets The row table sets to adjust 
        void adjustRowTs(std::vector<RowTs>& rowSets) const;

        /// @brief Get the maximum column index occupied by row table sets
        /// @param rowSets The row table sets
        /// @return The maximum column index
        int getRowMaxCol(const std::vector<RowTs>& rowSets) const;

        /// @brief Remove a tile from a specific tile set
        /// @param setIdx The index of the tile set
        /// @param indexInTs The index of the tile within the tile set
        void removeTile(int setIdx, int indexInTs);

        /// @brief Place a tile at a specific position on the table
        /// @param row The row index
        /// @param col The column index
        /// @param tile The tile to place
        /// @return True if the tile was placed successfully, false otherwise
        bool placeTile(int row, int col, const rummikub::common::Tile& tile);

        /// @brief Remove a tile from the player's rack
        /// @param row The row index
        /// @param col The column index
        void removeRackTile(int row, int col);

        /// @brief Place a tile on the player's rack
        /// @param row The row index
        /// @param col The column index
        /// @param tile The tile to place
        void placeRackTile(int row, int col, const rummikub::common::Tile& tile);

        /// @brief Ensure there is space in the rack for a new tile
        /// @param col The column index to ensure space for
        void ensureSpace(int col);

        /// @brief Shrink the grid space if there is unused space
        void shrinkSpace();

        /// @brief Sort the rack tiles by number
        void sortRackByNumber();

        /// @brief Sort the rack tiles by color
        void sortRackByColor();

        /// @struct Shockwave
        /// @brief Structure representing a shockwave effect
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

        /// @brief Active shockwave effects
        std::vector<Shockwave> shockwaves;

        /**
        * @brief Create a shockwave effect at the specified position with the given tile color
        * @param row The row index
        * @param col The column index
        * @param tileColor The color of the tile
        */
        void createShockwave(int row, int col, rummikub::common::TileColor tileColor);

        /// @struct AvatarInfo
        /// @brief Structure representing player avatar information
        struct AvatarInfo {
            int id = -1;
            std::string username;
            int rackCount = 0;
            std::string textureName = "avatar2.png";
        };

        /// @brief Player avatars information
        std::vector<AvatarInfo> avatars;

        /// @struct RackAnimationSlot
        /// @brief Structure representing a slot in the rack animation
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

        std::vector<RackAnimationSlot> rackAnimationSlots;
        std::unordered_map<int, float> rackAnimationStartTime;

        void startRackAnimation();
        float rackAnimationScale(int row, int col, float& out) const;
        bool rackAnimationHasSlot(int row, int col) const;

        int animationSoundId = -1;
        std::unordered_set<int> animationSlotSoundPlayed;

        struct ChatMessage {
            std::string sender;
            std::string text;
            bool self = false;
            std::chrono::system_clock::time_point timestamp;
        };

        bool chatOpen = false;
        bool chatInputActive = false;
        bool chatHasUnread = false;

        std::string chatInputText;
        std::deque<ChatMessage> chatMessages;
        std::size_t maxChatMessages = 128;

        float chatTimeCursor = 0.f;
        bool chatShowCursor = false;

        void sendChatMessage(const std::string& text);

        int gameMusicId = -1;
        std::vector<int> gameMusicPlaylist;
        std::size_t currentGameMusicIndex = 0;
        void playCurrentGameMusic();
};