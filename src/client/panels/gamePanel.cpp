#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <random>
#include <sstream>
#include <SFML/Graphics.hpp>

#include "client/panels/gamePanel.h"

#include "client/clientApp.h"
#include "client/panels/button.h"
#include "client/soundmanager.h"
#include "client/uiController.h"
#include "client/networkClient.h"
#include "common/message.h"
#include "common/tile.h"
#include <nlohmann/json.hpp>

/**
* @file gamePanel.cpp
* @brief Implements the GamePanel class for the game UI
* This source file contains the implementation of the GamePanel class,
* which manages the main game interface, including tile rendering,
* player interactions, and game state updates.
*/


static constexpr int POS_MULT = 100000; // pos encoding
static constexpr float ROW_DIST = 8.f;  // vertical padding multiplier
static constexpr int BASE_COLS = 16;    // base table columns
static constexpr int BASE_ROWS = 6;     // base table rows
static constexpr std::size_t MAX_AVATARS = 5;

/**
* @class GamePanel
* @brief Manages the main game panel UI
* This class handles rendering the game state, player interactions,
* and updating the UI elements during gameplay.
*/

/// @brief Constructs a GamePanel object
/// @param ui Reference to the UiController
/// Includes initialization of buttons and layout parameters
GamePanel::GamePanel(UiController& ui): Panel(ui) {
    returnButton = std::make_unique<Button>(150, 1000, 240, 100, sf::Vector2f(0, 0),
        "title_button.png", "ui-click.mp3", "Return", [&]() {
        uiController.switchToPanel("title");
    }, uiController);

    sortNumberButton = std::make_unique<Button>(1753, 850, 290, 100, sf::Vector2f(0,0),
        "title_button.png", "ui-click.mp3", "Number", [&]() {
            sortRackByNumber();
        }, uiController);

    sortColorButton = std::make_unique<Button>(1753, 980, 290, 100, sf::Vector2f(0,0),
        "title_button.png", "ui-click.mp3", "Color", [&]() {
            sortRackByColor();
        }, uiController);

    endTurnButton = std::make_unique<Button>(1753, 685, 0, 0, sf::Vector2f(0.20,0.20),
        "checkmark.png", "ui-click.mp3", "", [&]() {
            this->onEndTurn();
        }, uiController);

    resetTableButton = std::make_unique<Button>(1753, 475, 0, 0, sf::Vector2f(0.20,0.20),
        "return.png", "ui-click.mp3", "", [&]() {
            this->onResetTable();
        }, uiController);

    resumeButton = std::make_unique<Button>(960, 450, 0, 0, sf::Vector2f(0.30,0.30),
        "title_button.png", "ui-click.mp3", "Resume", [&]() {
            this->togglePauseMenu();
        }, uiController);

    leaveButton = std::make_unique<Button>(960, 580, 0, 0, sf::Vector2f(0.30,0.30),
        "title_button.png", "ui-click.mp3", "Leave", [&]() {
            this->handlePauseMenuLeave();
        }, uiController);

    chatButton = std::make_unique<Button>(168, 965, 0, 0, sf::Vector2f(0.28,0.28),
        "chatLogo.png", "ui-click.mp3", "", [&]() {
            uiController.getChatOverlay().toggleOpen();
        }, uiController);

    gridSize = sf::Vector2f(1200.f, 900.f);
    gridPos = sf::Vector2f( (1920.f - gridSize.x) / 2.f, (1080.f - gridSize.y) / 2.f - 70.f);
    cols = BASE_COLS;
    minCols = BASE_COLS;
    rows = BASE_ROWS;

    slotSize = 96.f;
    minSlotSize = 45.f;

    slotPadding = 2.f;
    slotWidth = slotSize;
    slotHeight = slotSize;
    tileScale = 1.f;

    rackRows = 2;
    rackCols = 13;
    rackMinCols = 13;
    rackSlotPadding = slotPadding;
    rackSlotWidth = slotSize;
    rackSlotHeight = slotSize;
    rackTileScale = 1.f;
    rackTiles.assign(rackRows, std::vector<std::optional<rummikub::common::Tile>>(rackMinCols, std::nullopt));
    rackMargin = 143.f;

    computeDimensions();

    turnIndicator.size = {280, 80};
    sf::Vector2f indicatorCenter(1753, 80);
    turnIndicator.position.x = indicatorCenter.x - turnIndicator.size.x * 0.5f;
    turnIndicator.position.y = indicatorCenter.y - turnIndicator.size.y * 0.5f;

    timerIndicator.size = {280, 80};
    sf::Vector2f timeIndicatorCenter(1753, 200);
    timerIndicator.position.x = timeIndicatorCenter.x - timerIndicator.size.x * 0.5f;
    timerIndicator.position.y = timeIndicatorCenter.y - timerIndicator.size.y * 0.5f;

    meldIndicator.size = {280, 80};
    sf::Vector2f meldIndicatorCenter(1753, 320);
    meldIndicator.position.x = meldIndicatorCenter.x - meldIndicator.size.x * 0.5f;
    meldIndicator.position.y = meldIndicatorCenter.y - meldIndicator.size.y * 0.5f;

    avatars.clear();
}

/// @brief Destructor for GamePanel
GamePanel::~GamePanel() = default;

/// @brief Called when entering the GamePanel
/// Initializes game state and UI elements, adds music playlist
void GamePanel::on_enter() {
    std::cout << "Entering Game" << std::endl;
    uiController.soundManager.stopAllMusic();
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
    uiController.inGame = true;

    lowTimerMusicId = uiController.soundManager.getIdFromFilename("timer_beep.mp3");
    animationSoundId = uiController.soundManager.getIdFromFilename("clink.mp3");

    // create playlist
    gameMusicPlaylist.clear();

    int baseId = uiController.soundManager.getIdFromFilename("gameMusic.mp3");
    if (baseId >= 0) gameMusicPlaylist.push_back(baseId);

    for (int i = 2; i <= 15; i++) {
        std::string filename = "gameMusic" + std::to_string(i) + ".mp3";
        int currId = uiController.soundManager.getIdFromFilename(filename);
        if (currId >= 0) gameMusicPlaylist.push_back(currId);
    }

    if (!gameMusicPlaylist.empty()) {
        static std::mt19937 rng{std::random_device{}()};
        std::shuffle(gameMusicPlaylist.begin(), gameMusicPlaylist.end(), rng);

        currentGameMusicIndex = 0;
        playCurrentGameMusic();
    }

    lowTimerActive = false;
    blinkOn = false;
    blinkTimer = 0.f;

    tableSets.clear();

    moving = false;
    movingFromTable = false;
    movingFromRack = false;
    movingPrevRow = -1;
    movingPrevCol = -1;
    movingPrevRackRow = -1;
    movingPrevRackCol = -1;
    movingSprite.reset();

    //rackTiles.assign(rackRows, std::vector<std::optional<rummikub::common::Tile>>(rackMinCols, std::nullopt));

    rackCols = rackMinCols;
    rackTiles.assign(rackRows, std::vector<std::optional<rummikub::common::Tile>>(rackCols, std::nullopt));
    rackAnimationEnded = false;

    computeDimensions();

    timerRemaining = 30.f;
    timerClock.restart();
    timerRunning = true;
    sentTimerEnded = false;

    initialMeldDone = false;

    {
        NetworkClient* nc = uiController.getNetworkClient();
        if (nc && nc->isConnected()) {
            Message msg;
            msg.type = rummikub::common::MessageType::GETGAMESTATE;;
            msg.payload = nlohmann::json::object();
            msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();
            nc->sendMessage(msg);
        }
    }
}

/// @brief Called when exiting the GamePanel
void GamePanel::on_exit() {
    std::cout << "Exiting GamePanel" << std::endl;
}

/// @brief Generates a unique key for a tile's rack position
static int rackKey(int row, int col) {
    return (row << 16) ^ col;
}

/// @brief Linear interpolation between two float values
static float lerp(float a, float b, float t) {return a + (b - a) * t;}

/// @brief Clamps a float value between 0 and 1
static float clamp01(float t) {return std::max(0.f, std::min(1.f, t));}

/// @brief Plays the current game music track from the playlist
void GamePanel::playCurrentGameMusic() {
    if (gameMusicPlaylist.empty()) return;

    gameMusicId = gameMusicPlaylist[currentGameMusicIndex];

    uiController.soundManager.playMusic(gameMusicId, false);

    changeMusicVolumeTimer();
}

/**
* @brief Sets the remaining time on the game timer
* @param seconds The number of seconds remaining
*/
void GamePanel::setTimerRemaining(float seconds) {
    timerRemaining = std::max(0.f, seconds);
    timerClock.restart();
    timerRunning = timerRemaining > 0.f;

    lowTimerActive = false;
    blinkOn = false;
    blinkTimer = 0.f;
    sentTimerEnded = false;

    changeMusicVolumeTimer();
}

void GamePanel::setInitialMeldDone(bool done) {
    initialMeldDone = done;
}

/**
* @brief Changes the music volume based on timer state
* Adjusts volume when low timer is active and it's the player's turn
*/
void GamePanel::changeMusicVolumeTimer() {
    if (!uiController.soundManager.getGlobalMusicOn()) return;
    if (gameMusicId < 0) return;

    if (lowTimerActive && isPlayerTurn() && uiController.soundManager.settingsVolume >= 20.f) {
        uiController.soundManager.setMusicVolume(gameMusicId, 20.f);
    } else {
        uiController.soundManager.setMusicVolume(gameMusicId, uiController.soundManager.settingsVolume);
    }
}

/**
* @brief Sets the list of avatars excluding the local player
* @param newAvatars Vector of AvatarInfo for all players
* @param localPlayerId The ID of the local player to exclude
* This function updates the avatars displayed in the game panel,
* excluding the local player's avatar.
*/
void GamePanel::setAvatars(const std::vector<AvatarInfo>& newAvatars, int localPlayerId) {
    avatars.clear();
    avatars.reserve(newAvatars.size());

    for (const auto& a : newAvatars) {
        if (a.id != localPlayerId) {
            avatars.push_back(a);
        }
    }
}

/**
* @brief Updates the rack counts for each avatar
* @param rackCounts Vector of pairs containing player ID and their rack count
* This function updates the number of tiles in each player's rack displayed in the game panel.
*/
void GamePanel::updateAvatarRackCounts(const std::vector<std::pair<int, int>>& rackCounts) {
    for (const auto& rc : rackCounts) {
        int pid = rc.first;
        int count = rc.second;

        for (auto& a : avatars) {
            if (a.id == pid) {
                a.rackCount = count;
                break;
            }
        }
    }
}

/**
* @brief Updates the tile shine effects
* @param dt Delta time since last update
*/
void GamePanel::updateTileShines(float dt) {
    shineFrameCounter++;

    // update
    for (auto& [id, tst] : tileShines) {
        if (!tst.active) continue;

        tst.elapsed += dt;
        if (tst.elapsed >= tst.duration) {
            tst.active = false;
            tst.elapsed = 0.f;
        }
    }

    // cleanup
    const std::uint64_t deleteAfter = 600;
    for (auto it = tileShines.begin(); it != tileShines.end();) {
        const auto& st = it->second;
        if (!st.active && shineFrameCounter - st.lastFrame > deleteAfter) {
            it = tileShines.erase(it);
        } else {
            ++it;
        }
    }
}

/**
* @brief Sets the player's rack tiles
* @param tiles Vector of Tiles to set in the rack
*/
void GamePanel::setRackFromTiles(const std::vector<rummikub::common::Tile>& tiles) {
    const int n = static_cast<int>(tiles.size());

    if (rackRows <= 0) return;

    bool rackCurrentlyEmpty = true;

    for (int r = 0; r < rackRows; r++) {
        for (const auto& c : rackTiles[r]) {
            if (c.has_value()) {
                rackCurrentlyEmpty = false;
                break;
            }
        }
        if (!rackCurrentlyEmpty) break;
    }

    bool isInitialRack = !rackAnimationEnded && rackCurrentlyEmpty && n == 14;

    if (isInitialRack) {
        rackTiles.assign(rackRows, std::vector<std::optional<rummikub::common::Tile>>(rackCols, std::nullopt));

        for (int i = 0; i < n; i++) {
            int row = i < 7 ? 0 : 1;
            int col = i < 7 ? i : i - 7;

            if (row >= rackRows) break;
            if (col < 0 || col >= rackCols) continue;

            rackTiles[row][col] = tiles[i];
        }

        computeRackDimensions();
        computeRackPos();

        startRackAnimation();
        rackAnimationEnded = true;
        return;
    }

    std::unordered_set<std::string> incomingIds;
    incomingIds.reserve(tiles.size());
    for (const auto& t : tiles) incomingIds.insert(t.id);

    bool removedAny = false;
    for (int r = 0; r < rackRows; r++) {
        for (auto& c : rackTiles[r]) {
            if (c.has_value() && !incomingIds.contains(c->id)) {
                c.reset();
                removedAny = true;
            }
        }
    }

    std::unordered_set<std::string> oldIds;

    for (int r = 0; r < rackRows; r++) {
        for (auto & c : rackTiles[r]) {
            if (c.has_value()) {
                oldIds.insert(c->id);
            }
        }
    }

    std::vector<rummikub::common::Tile> newTiles;
    newTiles.reserve(n);

    for (const auto& t : tiles) {
        if (!oldIds.contains(t.id)) {
            newTiles.push_back(t);
        }
    }

    if (newTiles.empty()) {
        if (removedAny) {
            computeRackDimensions();
            computeRackPos();
        }
        return;
    }

    const int firstRowLimit = std::min(12, rackCols);

    for (int r = 0; r < rackRows; r++) {
        if (static_cast<int>(rackTiles[r].size()) < rackCols) {
            rackTiles[r].resize(rackCols, std::nullopt);
        }
    }

    std::vector<std::pair<int, int>> newSlots;

    for (const auto& t : newTiles) {
        bool placed = false;

        int row0Cols = std::min(firstRowLimit, static_cast<int>(rackTiles[0].size()));

        for (int c = 0; c < row0Cols && !placed; c++) {
            if (!rackTiles[0][c].has_value()) {
                rackTiles[0][c] = t;
                newSlots.emplace_back(0, c);
                placed = true;
            }
        }

        int row1Cols = static_cast<int>(rackTiles[1].size());
        for (int c = 0; c < row1Cols && !placed; c++) {
            if (!rackTiles[1][c].has_value()) {
                rackTiles[1][c] = t;
                newSlots.emplace_back(1, c);
                placed = true;
            }
        }
    }

    computeRackDimensions();
    computeRackPos();

    if (!newSlots.empty()) {
        startRackAnimationForSlots(newSlots);
    }
}

/**
* @brief Computes the positions of tiles on the table
* @return A map of tile IDs to their positions on the table
*/
std::unordered_map<std::string, TilePos> GamePanel::computeTilePos() {
    std::unordered_map<std::string, TilePos> result;

    for (int r = 0; r < rows; r++) {
        std::vector<RowTs> rowSets = buildRowTs(r);

        for (const auto& rs : rowSets) {
            for (std::size_t i = 0; i < rs.tiles.size(); i++) {
                const auto& t = rs.tiles[i];
                int c = rs.startCol + static_cast<int>(i);

                result[t.id] = TilePos{r, c, t.color};
            }
        }
    }

    return result;
}

/**
* @brief Sets the table state with new sets of tiles
* @param newTable Vector of TableSet representing the new table state
* This function updates the table sets and computes tile positions,
* triggering shockwave effects for newly added or moved tiles.
*/
void GamePanel::setTableState(const std::vector<rummikub::common::TableSet>& newTable) {
    const std::vector<rummikub::common::TableSet> oldTable = tableSets;
    const bool hadTiles = !oldTable.empty();

    std::unordered_map<std::string, TilePos> oldPositions;
    if (hadTiles) {
        auto temp = tableSets;
        tableSets   = oldTable;
        oldPositions = computeTilePos();
        tableSets   = temp;
    }


    tableSets = newTable;

    int maxCols = std::max(1, static_cast<int>(std::floor(gridSize.x / minSlotSize)));

    ensureSpace(maxCols - 1);
    shrinkSpace();

    std::unordered_map<std::string, TilePos> newPositions = computeTilePos();

    bool shouldDisplay = hadPreviousState && !suppressShockwave;
    suppressShockwave = false;
    hadPreviousState = true;

    if (shouldDisplay) {
        for (const auto& [id, newPos] : newPositions) {
            auto it = oldPositions.find(id);
            bool isNewTile = it == oldPositions.end();
            bool moved     = !isNewTile && (it->second.row != newPos.row || it->second.col != newPos.col);

            if (isNewTile || moved) {
                createShockwave(newPos.row, newPos.col, newPos.color);
                uiController.soundManager.play(uiController.soundManager.getIdFromFilename("impactsound.mp3"));
            }
        }
    }

    moving = false;
    movingFromTable = false;
    movingFromRack = false;
    movingPrevRow = -1;
    movingPrevCol = -1;
    movingPrevRackRow = -1;
    movingPrevRackCol = -1;
    movingSprite.reset();
}

/**
* @brief Triggers a flash effect on the table
* @param valid True for a valid move (green flash), false for invalid (red flash
*/
void GamePanel::triggerTableFlash(bool valid) {
    TableFlash f;

    int invalidSoundId = uiController.soundManager.getIdFromFilename("invalidSound.mp3");
    int validSoundId = uiController.soundManager.getIdFromFilename("validSound.mp3");

    if (valid) {
        f.color = sf::Color::Green;
        if (validSoundId >= 0) {
            uiController.soundManager.play(validSoundId);
        }
    } else {
        f.color = sf::Color::Red;
        if (invalidSoundId >= 0) {
            uiController.soundManager.play(invalidSoundId);
        }
    }

    f.clock.restart();
    validationTableFlash = f;
}


/// @brief Updates the game panel state each frame
void GamePanel::tick() {
    if (pauseMenuOpen) {
        resumeButton->tick();
        leaveButton->tick();
    } else if (!serverPausedGame && !rackAnimationActive) {
        //returnButton->tick();
        sortNumberButton->tick();
        sortColorButton->tick();
        endTurnButton->tick();
        resetTableButton->tick();
        chatButton->tick();
    }

    // update shockwaves
    for (auto it = shockwaves.begin(); it != shockwaves.end();) {
        float elapsedSeconds = it->clock.getElapsedTime().asSeconds();
        float currRadius = elapsedSeconds * it->speed;

        if (currRadius > it->maxRadius + it->thickness + it->fade) {
            it = shockwaves.erase(it);
        } else {
            ++it;
        }
    }

    // update table flash
    if (validationTableFlash.has_value()) {
        float t = validationTableFlash->clock.getElapsedTime().asSeconds();
        if (t > validationTableFlash->duration) {
            validationTableFlash.reset();
        }
    }

    // update playlist
    if (!gameMusicPlaylist.empty() && uiController.soundManager.isMusic(gameMusicId)) {
        if (uiController.soundManager.getMusicStatus(gameMusicId) == sf::Music::Status::Stopped) {
            currentGameMusicIndex = (currentGameMusicIndex + 1) % gameMusicPlaylist.size();
            playCurrentGameMusic();
        }
    }

    // update timer
    float dt = timerClock.restart().asSeconds();

    float turnDt = serverPausedGame ? 0.f : dt;

    if (serverPausedGame && serverPauseCountdown > 0.f) {
        serverPauseCountdown = std::max(0.f, serverPauseCountdown - dt);
    }

    if (timerRunning && timerRemaining > 0.f) {
        timerRemaining = std::max(0.f, timerRemaining - turnDt);
        if (timerRemaining <= 0.f) {
            timerRunning = false;
            if (!sentTimerEnded && isPlayerTurn()) {
                onTimerEnded();
                sentTimerEnded = true;
            }
        }
    }

    // start low timer behaviour
    if (!lowTimerActive && timerRemaining > 0.f && timerRemaining <= 10.f && isPlayerTurn()) {
        lowTimerActive = true;
        blinkTimer = 0.f;
        blinkOn = true;

        changeMusicVolumeTimer();
    }

    // update blink behaviour and end low timer
    if (lowTimerActive && isPlayerTurn()) {
        blinkTimer += turnDt;

        if (blinkTimer >= 0.5f) {
            blinkOn = !blinkOn;
            blinkTimer = 0.f;

            if (blinkOn && lowTimerMusicId >= 0) {
                uiController.soundManager.play(lowTimerMusicId);
            }
        }

        if (timerRemaining <= 0.f) {
            lowTimerActive = false;
            blinkOn = false;
            blinkTimer = 0.f;

            changeMusicVolumeTimer();
        }
    }

    computeDimensions();

    if (rackAnimationActive) {
        if (!serverPausedGame) {
            rackAnimationElapsed += dt;
        }

        for (const auto& rs : rackAnimationSlots) {
            int key = rackKey(rs.row, rs.col);

            if (rackAnimationElapsed - rs.start >= rackAnimationDuration) {
                if (animationSlotSoundPlayed.insert(key).second) {
                    uiController.soundManager.play(animationSoundId);
                }
            }
        }

        if (rackAnimationElapsed >= rackAnimationEndTime) {
            rackAnimationActive = false;
            rackAnimationStartTime.clear();
            rackAnimationSlots.clear();
        }
    }

    uiController.getChatOverlay().tick(dt);

    updateTileShines(dt);
}

/// @brief Checks if it's the local player's turn
/// @return True if it's the local player's turn, false otherwise
bool GamePanel::isPlayerTurn() {
    return uiController.getClientApp()->getLocalId() == currentPlayerIdTurn;
}

/// @brief Sets the server paused state
/// @param paused True to pause the game, false to resume
void GamePanel::setServerPausedGame(bool paused) {
    if (paused == serverPausedGame) return;

    serverPausedGame = paused;

    timerClock.restart();
}

void GamePanel::setServerPauseCountdown(float seconds) {
    serverPauseCountdown = seconds;
}


/// @brief Switches pause menu visibility
void GamePanel::togglePauseMenu() {
    pauseMenuOpen = !pauseMenuOpen;
}



/// @brief Handles the leave action from the pause menu
void GamePanel::handlePauseMenuLeave() {
    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client available");
        return;
    }

    if (nc->isConnected()) {
        Message msg;
        msg.type = rummikub::common::MessageType::SENDLEAVELOBBY;
        msg.payload = nlohmann::json::object();
        msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();

        try {
            bool success = nc->sendMessage(msg);

            if (success) {
                uiController.setNotificationColor(sf::Color::Yellow);
                uiController.displayNotification("Left lobby!");
            } else {
                uiController.setNotificationColor(sf::Color::Red);
                uiController.displayNotification("Failed to send leave lobby");
            }
        } catch (const std::exception& e) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification(std::string("Sending failed: ") + e.what());
        }

        uiController.switchToPanel("connection");
    } else {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not connected to server");

        uiController.switchToPanel("title");
    }

    pauseMenuOpen = false;
}

/**
* @brief Checks if a rack animation is active for a specific slot
* @param row The row index of the rack slot
* @param col The column index of the rack slot
* @return True if the slot has an active animation, false otherwise
*/
bool GamePanel::rackAnimationHasSlot(int row, int col) const {
    return rackAnimationStartTime.find(rackKey(row, col)) != rackAnimationStartTime.end();
}

/// @brief Starts the rack animation for all occupied slots
void GamePanel::startRackAnimation() {
    rackAnimationSlots.clear();
    rackAnimationStartTime.clear();
    animationSlotSoundPlayed.clear();

    // find occupied rack slots
    for (int r = 0; r < rackRows; r++) {
        for (int c = 0; c < static_cast<int>(rackTiles[r].size()); c++) {
            if (rackTiles[r][c].has_value()) {
                rackAnimationSlots.push_back({r, c, 0.f});
            }
        }
    }

    std::sort(rackAnimationSlots.begin(), rackAnimationSlots.end(),
        [](const RackAnimationSlot& a, const RackAnimationSlot& b) {
            if (a.row != b.row) return a.row < b.row;
            return a.col < b.col;
    });

    rackAnimationDuration = 0.3f;
    rackAnimationStagger = rackAnimationDuration * 0.5f;

    float t = 0.f;

    // first row
    int countRow0 = 0;
    for (auto& rs : rackAnimationSlots) {
        if (rs.row != 0) continue;
        rs.start = t;
        rackAnimationStartTime[rackKey(rs.row, rs.col)] = rs.start;
        t += rackAnimationStagger;
        countRow0++;
    }

    if (countRow0 > 0) {
        float lastRowStart = (static_cast<float>(countRow0) - 1) * rackAnimationStagger;
        t = lastRowStart + 0.5f * rackAnimationDuration;
    } else {
        t = 0.f;
    }

    // second row
    for (auto& rs : rackAnimationSlots) {
        if (rs.row == 0) continue;
        rs.start = t;
        rackAnimationStartTime[rackKey(rs.row, rs.col)] = rs.start;
        t += rackAnimationStagger;
    }

    rackAnimationElapsed = 0.f;
    rackAnimationActive = !rackAnimationSlots.empty();
    rackAnimationEndTime = (rackAnimationSlots.empty() ? 0.f : (t + rackAnimationDuration));
}

/**
* @brief Starts the rack animation for specific slots
* @param slots Vector of pairs representing the (row, col) of slots to animate
* This function initializes the rack animation for the specified slots,
* setting up the necessary timing and state for the animation effect.
*/
void GamePanel::startRackAnimationForSlots(const std::vector<std::pair<int, int>>& slots) {
    rackAnimationSlots.clear();
    rackAnimationStartTime.clear();
    animationSlotSoundPlayed.clear();

    for (auto [r, c] : slots) {
        RackAnimationSlot rs;
        rs.row = r;
        rs.col = c;
        rs.start = 0.f;
        rackAnimationSlots.push_back(rs);
        rackAnimationStartTime[rackKey(rs.row, rs.col)] = rs.start;
    }

    rackAnimationDuration = 1.5f;
    rackAnimationStagger = 0.f;

    rackAnimationElapsed = 0.f;
    rackAnimationActive = !rackAnimationSlots.empty();
    rackAnimationEndTime = rackAnimationSlots.empty() ? 0.f : rackAnimationDuration;
}

/**
* @brief Computes the scale for a rack tile during animation
* @param row The row index of the rack tile
* @param col The column index of the rack tile
* @param out Reference to a float to store the opacity scale
* @return The scale multiplier for the tile during animation
*/
float GamePanel::rackAnimationScale(int row, int col, float& out) const {
    out = 1.f;

    auto it = rackAnimationStartTime.find(rackKey(row, col));
    if (!rackAnimationActive || it == rackAnimationStartTime.end()) {
        return 1.f;
    }

    float start = it->second;
    float time = rackAnimationElapsed - start;

    if (time < 0.f) {
        out = 0.f;
        return 0.f;
    }

    float p = std::clamp(time / rackAnimationDuration, 0.f, 1.f);

    float easeOut = 1.f - std::pow(1.f - p, 3.f);

    float scaleMul = 0.05f + 0.95f * easeOut;

    out = std::clamp(p * 1.2f, 0.f, 1.f);

    return scaleMul;
}

////////////////////////////////////////////////////////////////////////////////

/// @brief Handles the end turn action
void GamePanel::onEndTurn() {
    if (!isPlayerTurn()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not your turn dumbass");
        return;
    }

    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client available");
        return;
    }

    if (!nc->isConnected()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not connected to server");
        return;
    }

    Message msg;
    msg.type = rummikub::common::MessageType::ENDTURN;
    msg.payload = nlohmann::json::object();

    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            //uiController.setNotificationColor(sf::Color::Green);
            //uiController.displayNotification("Ending turn...");
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to end turn");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/// @brief Handles the reset table action
void GamePanel::onResetTable() {
    if (!isPlayerTurn()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not your turn dumbass");
        return;
    }

    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client available");
        return;
    }

    if (!nc->isConnected()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not connected to server");
        return;
    }

    Message msg;
    msg.type = rummikub::common::MessageType::SENDTABLERESET;
    msg.payload = nlohmann::json::object();
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            uiController.setNotificationColor(sf::Color::Yellow);
            uiController.displayNotification("Skill issue... Table reset!");
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to reset table");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/// @brief Handles the timer ended action
void GamePanel::onTimerEnded() {
    if (!isPlayerTurn()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not your turn dumbass");
        return;
    }

    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client available");
        return;
    }

    if (!nc->isConnected()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not connected to server");
        return;
    }

    Message msg;
    msg.type = rummikub::common::MessageType::SENDTIMERENDED;
    msg.payload = nlohmann::json::object();
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to send end of timer");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/// @brief Sends the current table state to the server
void GamePanel::sendTableState() {
    if (!isPlayerTurn()) {
        return;
    }

    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client available");
        return;
    }

    if (!nc->isConnected()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not connected to server");
        return;
    }

    Message msg;
    msg.type = rummikub::common::MessageType::SENDTABLESTATE;
    msg.payload = nlohmann::json::object();

    nlohmann::json tableArray = nlohmann::json::array();

    for (const auto& ts : tableSets) {
        tableArray.push_back(ts);
    }

    msg.payload["table"] = tableArray;

    nlohmann::json rackArray = nlohmann::json::array();
    for(const std::vector<std::optional<rummikub::common::Tile>>& row: this->rackTiles){
        for(const std::optional<rummikub::common::Tile>& tile: row){
            if(tile.has_value()){
                rackArray.push_back(tile.value());
            }
        }
    }

    msg.payload["rack"] = rackArray;
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            //uiController.setNotificationColor(sf::Color::Yellow);
            //uiController.displayNotification("Sent table state");
            suppressShockwave = true;
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to send table state");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/**
* @brief Retrieves the texture for a given tile
* @param ui Reference to the UiController
* @param t The tile for which to get the texture
* @return Pointer to the texture of the tile
*/
const sf::Texture* GamePanel::tileTexture(const UiController& ui, const rummikub::common::Tile& t) {
    if (t.isJoker) {
        if (t.id.find("joker_r") != std::string::npos) {
            return ui.imageManager.getTexture(ui.imageManager.getIdFromFilename("tile_joker_r.png"));
        }
        return ui.imageManager.getTexture(ui.imageManager.getIdFromFilename("tile_joker_b.png"));
    }

    std::string fileName;

    switch (t.color) {
    case rummikub::common::TileColor::BLACK:
        fileName = "tile_b" + std::to_string(t.number) + ".png";
        break;
    case rummikub::common::TileColor::BLUE:
        fileName = "tile_c" + std::to_string(t.number) + ".png";
        break;
    case rummikub::common::TileColor::RED:
        fileName = "tile_r" + std::to_string(t.number) + ".png";
        break;
    case rummikub::common::TileColor::YELLOW:
        fileName = "tile_y" + std::to_string(t.number) + ".png";
        break;
    default:
        fileName = "tile_joker_b.png";
        break;
    }

    return ui.imageManager.getTexture(ui.imageManager.getIdFromFilename(fileName));
}

/// @brief Computes the dimensions of the game grid and tiles
void GamePanel::computeDimensions() {
    slotWidth = gridSize.x / static_cast<float>(cols);
    slotHeight = gridSize.y / static_cast<float>(rows);

    slotWidth = std::max(slotWidth, minSlotSize);
    slotHeight = std::max(slotHeight, minSlotSize);

    float horizontalPadding = slotPadding;
    float verticalPadding = slotPadding * ROW_DIST;

    const sf::Texture* texture = uiController.imageManager.getTexture(
        uiController.imageManager.getIdFromFilename("tile_joker_b.png"));

    if (!texture) return;

    float texWidth = static_cast<float>(texture->getSize().x);
    float texHeight = static_cast<float>(texture->getSize().y);

    if (texWidth <= 0.f || texHeight <= 0.f) return;

    float innerWidth = std::max(1.f, slotWidth  - horizontalPadding);
    float innerHeight = std::max(1.f, slotHeight - verticalPadding);

    float scaleWidth = innerWidth / texWidth;
    float scaleHeight = innerHeight / texHeight;

    tileScale = std::min(scaleWidth, scaleHeight);

    if (tileScale <= 0.f) tileScale = 1.f;

    slotWidth = texWidth * tileScale + horizontalPadding;
    slotHeight = texHeight * tileScale + verticalPadding;

    if (slotWidth < minSlotSize) slotWidth = minSlotSize;
    if (slotHeight < minSlotSize) slotHeight = minSlotSize;

    computeRackDimensions();
    computeRackPos();
}

/// @brief Computes the dimensions of the player's rack
void GamePanel::computeRackDimensions() {
    int maxCols = std::max(1, static_cast<int>(std::floor(gridSize.x / minSlotSize)));
    int currCols = std::clamp(rackCols, 1, maxCols);

    rackSlotWidth = gridSize.x / static_cast<float>(currCols);
    rackSlotWidth = std::max(rackSlotWidth, minSlotSize);

    float rackHeight = 300.f;
    rackSlotHeight = rackHeight / static_cast<float>(rackRows);
    rackSlotHeight = std::max(rackSlotHeight, minSlotSize);

    float horizontalPadding = rackSlotPadding;
    float verticalPadding = rackSlotPadding * ROW_DIST;

    const sf::Texture* texture = uiController.imageManager.getTexture(
        uiController.imageManager.getIdFromFilename("tile_joker_b.png"));

    if (!texture) return;

    float texWidth = static_cast<float>(texture->getSize().x);
    float texHeight = static_cast<float>(texture->getSize().y);

    if (texWidth <= 0.f || texHeight <= 0.f) return;

    float innerWidth = std::max(1.f, rackSlotWidth  - horizontalPadding);
    float innerHeight = std::max(1.f, rackSlotHeight - verticalPadding);

    float scaleWidth = innerWidth / texWidth;
    float scaleHeight = innerHeight / texHeight;

    rackTileScale = std::min(scaleWidth, scaleHeight);

    if (rackTileScale <= 0.f) rackTileScale = 1.f;

    rackSlotWidth = texWidth * rackTileScale + horizontalPadding;
    rackSlotHeight = texHeight * rackTileScale + verticalPadding;

    if (rackSlotWidth * static_cast<float>(currCols) > gridSize.x) {
        float newInnerWidth = std::max(1.f, (gridSize.x / static_cast<float>(currCols)) - horizontalPadding);
        float newScale = std::max(1e-6f, newInnerWidth / texWidth);
        rackTileScale = std::min(rackTileScale, newScale);
        rackSlotWidth = texWidth * rackTileScale + horizontalPadding;
    }

    float maxHeight = rackHeight / static_cast<float>(rackRows);

    if (rackSlotHeight > maxHeight) {
        float newInnerHeight = std::max(1.f, maxHeight - verticalPadding);
        float newScale = std::max(1e-6f, newInnerHeight / texHeight);
        rackTileScale = std::min(rackTileScale, newScale);
        rackSlotHeight = texHeight * rackTileScale + verticalPadding;
        rackSlotWidth = texWidth * rackTileScale + horizontalPadding;
    }

    rackSlotWidth  = std::max(rackSlotWidth, minSlotSize);
    rackSlotHeight = std::max(rackSlotHeight, minSlotSize);
}

/// @brief Computes the position of the player's rack
void GamePanel::computeRackPos() {
    int maxCols = std::max(1, static_cast<int>(std::floor(gridSize.x / minSlotSize)));

    int neededCols = rackMinCols;
    for (int r = 0; r < rackRows; r++) {
        int lastOccupied = -1;
        for (int c = static_cast<int>(rackTiles[r].size()) - 1; c >= 0; c--) {
            if (rackTiles[r][c].has_value()) {
                lastOccupied = c;
                break;
            }
        }

        int wantCols = std::max(rackMinCols, lastOccupied + 2);

        wantCols = std::min(wantCols, maxCols);

        if (static_cast<int>(rackTiles[r].size()) > wantCols) {
            rackTiles[r].resize(wantCols);
        } else if (static_cast<int>(rackTiles[r].size()) < wantCols) {
            rackTiles[r].resize(wantCols, std::nullopt);
        }

        neededCols = std::max(neededCols, wantCols);
    }

    rackCols = std::clamp(neededCols, rackMinCols, maxCols);

    float rackWidth = static_cast<float>(rackCols) * rackSlotWidth;

    float rackX = gridPos.x + (gridSize.x - rackWidth) / 2.f;

    float rackY = gridPos.y + gridSize.y - static_cast<float>(rackRows) * rackSlotHeight + rackMargin;

    rackPos = {rackX, rackY};
}

// draw helpers
/**
* @brief Gets the grid slot indices for a given position
* @param p The position to check
* @return A Vector2i containing the (row, col) indices of the slot
* This helper function calculates which slot in the game grid corresponds to the given position.
*/
sf::Vector2i GamePanel::getSlot(const sf::Vector2f& p) const {
    sf::Vector2f localPos = p - gridPos;

    int col = static_cast<int>(std::floor(localPos.x / slotWidth));
    int row = static_cast<int>(std::floor(localPos.y / slotHeight));

    return {row, col};
}

/**
* @brief Gets the bounds of a specific grid slot
* @param row The row index of the slot
* @param col The column index of the slot
* @return A FloatRect representing the bounds of the slot
* This helper function calculates the bounding rectangle of a specific slot in the game grid.
*/
sf::FloatRect GamePanel::slotBounds(int row, int col) const {
    return {{gridPos.x + static_cast<float>(col) * slotWidth, gridPos.y + static_cast<float>(row) * slotHeight}, {slotWidth, slotHeight}};
}

/**
* @brief Gets the rack slot indices for a given position
* @param p The position to check
* @return A Vector2i containing the (row, col) indices of the rack slot
* This helper function calculates which slot in the player's rack corresponds to the given position.
*/
sf::Vector2i GamePanel::getRackSlot(const sf::Vector2f& p) const {
    sf::Vector2f localPos = p - rackPos;

    int col = static_cast<int>(std::floor(localPos.x / rackSlotWidth));
    int row = static_cast<int>(std::floor(localPos.y / rackSlotHeight));

    return {row, col};
}

/**
* @brief Gets the bounds of a specific rack slot
* @param row The row index of the rack slot
* @param col The column index of the rack slot
* @return A FloatRect representing the bounds of the rack slot
* This helper function calculates the bounding rectangle of a specific slot in the player's rack.
*/
sf::FloatRect GamePanel::rackSlotBounds(int row, int col) const {
    return {{rackPos.x + static_cast<float>(col) * rackSlotWidth, rackPos.y + static_cast<float>(row) * rackSlotHeight}, {rackSlotWidth, rackSlotHeight}};
}

/**
* @brief Adjusts the tile scale for a given texture
* @param texture Pointer to the texture of the tile
* @return The adjusted scale multiplier for the tile
* This function computes the appropriate scale for a tile texture to fit within the grid slot,
* taking into account padding and slot dimensions.
*/
float GamePanel::adjustTileScale(const sf::Texture* texture) const {
    if (!texture) return tileScale;

    float texWidth = static_cast<float>(texture->getSize().x);
    float texHeight = static_cast<float>(texture->getSize().y);

    if (texWidth <= 0.f || texHeight <= 0.f) return tileScale;

    float horizontalPadding = slotPadding;
    float verticalPadding = slotPadding * ROW_DIST;

    float targetWidth = std::max(1.f, slotWidth - horizontalPadding);
    float targetHeight = std::max(1.f, slotHeight - verticalPadding);

    float newX = targetWidth / texWidth;
    float newY = targetHeight / texHeight;

    return std::min(newX, newY);
}

/**
* @brief Adjusts the tile scale for a given texture in the rack
* @param texture Pointer to the texture of the tile
* @return The adjusted scale multiplier for the tile in the rack
* This function computes the appropriate scale for a tile texture to fit within the rack slot,
* taking into account padding and slot dimensions.
*/
float GamePanel::adjustRackTileScale(const sf::Texture* texture) const {
    if (!texture) return rackTileScale;

    float texWidth = static_cast<float>(texture->getSize().x);
    float texHeight = static_cast<float>(texture->getSize().y);

    if (texWidth <= 0.f || texHeight <= 0.f) return rackTileScale;

    float horizontalPadding = rackSlotPadding;
    float verticalPadding = rackSlotPadding * ROW_DIST;

    float targetWidth = std::max(1.f, rackSlotWidth - horizontalPadding);
    float targetHeight = std::max(1.f, rackSlotHeight - verticalPadding);

    float newX = targetWidth / texWidth;
    float newY = targetHeight / texHeight;

    return std::min(newX, newY);
}




////////////////////////////////////////////////////////////////////////////////////////////

/**
* @brief Draws the background of the game panel
* @param window Reference to the RenderWindow where the background will be drawn
* This function renders the background elements of the game panel, including the gradient
* tiles and the wooden table mat and rack mat.
*/
void GamePanel::drawBackground(sf::RenderWindow& window) {
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("gradientTiles.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));


        window.draw(sprite);

        sf::RectangleShape darken(sf::Vector2f(1920.f, 1080.f));
        darken.setFillColor(sf::Color(0, 0, 0, 90));
        window.draw(darken);
    }

    // draw table mat
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("wooden_mat.png"))) {
        sf::Sprite sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        sprite.setOrigin({textureX / 2, textureY / 2});

        sf::Vector2f targetSize(1252, 740);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        sprite.setPosition({962, 375});

        window.draw(sprite);
    }

    // draw rack mat
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("wooden_rackmat.png"))) {
        sf::Sprite sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        sprite.setOrigin({textureX / 2, textureY / 2});

        sf::Vector2f targetSize(1252, 310);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        sprite.setPosition({962, 920});

        window.draw(sprite);
    }
}

// draw table background and slots
/**
* @brief Draws the game grid and its slots
* @param window Reference to the RenderWindow where the grid will be drawn
* This function renders the grid slots of the game panel, providing a visual structure
* for placing tiles during gameplay.
*/
void GamePanel::drawGrid(sf::RenderWindow& window) {
    sf::Vector2f renderGridSize(static_cast<float>(cols) * slotWidth, static_cast<float>(rows) * slotHeight);

    /*sf::RectangleShape bgGrid(renderGridSize);
    bgGrid.setPosition(gridPos);
    bgGrid.setFillColor(sf::Color(255, 255, 255, 10));
    bgGrid.setOutlineColor(sf::Color(255, 255, 255, 50));
    bgGrid.setOutlineThickness(5.f);
    window.draw(bgGrid);*/

    float horizontalPadding = slotPadding;
    float verticalPadding = slotPadding * ROW_DIST;

    float innerOffX = horizontalPadding * 0.5f;
    float innerOffY = verticalPadding * 0.5f;
    float innerWidth = std::max(1.f, slotWidth - horizontalPadding);
    float innerHeight = std::max(1.f, slotHeight - verticalPadding);

    // draw slots
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            sf::FloatRect sb = slotBounds(r, c);

            sf::RectangleShape slotSquare({innerWidth, innerHeight});
            slotSquare.setPosition({sb.position.x + innerOffX, sb.position.y + innerOffY});
            slotSquare.setFillColor(sf::Color(255, 255, 255, 10));
            window.draw(slotSquare);
        }
    }
}

/**
* @brief Draws shockwave effects on the game grid
* @param window Reference to the RenderWindow where the shockwaves will be drawn
* This function renders shockwave effects that emanate from specific grid slots,
* creating a dynamic visual effect during gameplay.
*/
void GamePanel::drawShockwave(sf::RenderWindow& window) {
    if (shockwaves.empty()) return;

    float horizontalPadding = slotPadding;
    float verticalPadding = slotPadding * ROW_DIST;

    float innerOffX = horizontalPadding * 0.5f;
    float innerOffY = verticalPadding * 0.5f;
    float innerWidth = std::max(1.f, slotWidth - horizontalPadding);
    float innerHeight = std::max(1.f, slotHeight - verticalPadding);


    for (const auto& sw : shockwaves) {
        float elapsedSeconds = sw.clock.getElapsedTime().asSeconds();
        float currRadius = elapsedSeconds * sw.speed;

        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                float distanceX = static_cast<float>(c - sw.originCol);
                float distanceY = static_cast<float>(r - sw.originRow);
                float distance = std::sqrt(distanceX * distanceX + distanceY * distanceY);

                float difference = std::abs(distance - currRadius);

                float halfThickness = sw.thickness * 0.5f;
                float range = halfThickness + sw.fade;

                if (difference <= range) {
                    float sigma = std::max(0.001f, range * 0.45f);

                    float influence = std::exp(-(difference * difference) / (2.f * sigma * sigma));

                    float progress = 0.f;
                    if (sw.maxRadius > 0.f) {
                        progress = std::clamp(currRadius / sw.maxRadius, 0.f, 1.f);
                    }

                    float attenuation = 1.f - progress;

                    influence *= attenuation;

                    float contribution = sw.peakAlpha * influence;
                    if (contribution <= 0.5f) continue;

                    int alpha = static_cast<int>(std::round(std::min(255.f, contribution)));

                    sf::FloatRect sb = slotBounds(r, c);

                    sf::RectangleShape ringSquare({innerWidth, innerHeight});
                    ringSquare.setPosition({sb.position.x + innerOffX, sb.position.y + innerOffY});

                    sf::Color currColor = sw.color;
                    currColor.a = alpha;
                    ringSquare.setFillColor(currColor);
                    window.draw(ringSquare);
                }
            }
        }
    }
}


// draw table tiles
/**
* @brief Draws the tiles on the game table
* @param window Reference to the RenderWindow where the tiles will be drawn
* This function renders the tiles that are currently placed on the game table, 
* positioning them according to their assigned slots.
*/
void GamePanel::drawTable(sf::RenderWindow& window) {
    for (const auto &ts : tableSets) {
        // encode position
        int rowTs = ts.position / POS_MULT;
        int colTs = ts.position % POS_MULT;

        for (size_t i = 0; i < ts.tiles.size(); i++) {
            const rummikub::common::Tile& t = ts.tiles[i];
            const sf::Texture* texture = tileTexture(uiController, t);
            if (!texture) continue;

            sf::Sprite tileSprite(*texture);
            float currScale = adjustTileScale(texture);
            tileSprite.setScale({currScale, currScale});

            sf::FloatRect spriteGb = tileSprite.getGlobalBounds();

            sf::FloatRect sb = slotBounds(rowTs, colTs + static_cast<int>(i));

            float px = sb.position.x + (sb.size.x - spriteGb.size.x) / 2.f;
            float py = sb.position.y + (sb.size.y - spriteGb.size.y) / 2.f;
            tileSprite.setPosition({px, py});

            window.draw(tileSprite);
            drawTileShine(window, tileSprite, t.id);
        }
    }
}

// draw rack background, slots and tiles
/**
* @brief Draws the player's rack and its tiles
* @param window Reference to the RenderWindow where the rack will be drawn
* This function renders the player's rack, including the slots and any tiles currently held by the player
*/
void GamePanel::drawRack(sf::RenderWindow& window) {
    int currCols = std::max(1, rackCols);

    sf::Vector2f renderRackSize(static_cast<float>(currCols) * rackSlotWidth, static_cast<float>(rackRows) * rackSlotHeight);

    float horizontalPadding = rackSlotPadding;
    float verticalPadding = rackSlotPadding * ROW_DIST;

    float innerOffX = horizontalPadding * 0.5f;
    float innerOffY = verticalPadding * 0.5f;
    float innerWidth = std::max(1.f, rackSlotWidth - horizontalPadding);
    float innerHeight = std::max(1.f, rackSlotHeight - verticalPadding);

    // draw slots
    for (int r = 0; r < rackRows; r++) {
        for (int c = 0; c < currCols; c++) {
            sf::FloatRect sb = rackSlotBounds(r, c);

            sf::RectangleShape slotSquare({innerWidth, innerHeight});
            slotSquare.setPosition({sb.position.x + innerOffX, sb.position.y + innerOffY});
            slotSquare.setFillColor(sf::Color(255, 255, 255, 10));
            window.draw(slotSquare);
        }
    }

    // draw tiles
    for (int r = 0; r < rackRows; ++r) {
        for (int c = 0; c < static_cast<int>(rackTiles[r].size()); c++) {
            if (!rackTiles[r][c].has_value()) continue;

            const rummikub::common::Tile& t = *rackTiles[r][c];
            const sf::Texture* texture = tileTexture(uiController, t);
            if (!texture) continue;

            sf::Sprite tileSprite(*texture);
            float currScale = adjustRackTileScale(texture);

            float alpha = 1.f;
            float mul = rackAnimationScale(r, c, alpha);

            if (rackAnimationActive && rackAnimationHasSlot(r, c) && alpha <= 0.f) {
                continue;
            }

            currScale *= mul;

            tileSprite.setScale({currScale, currScale});

            if (rackAnimationActive && rackAnimationHasSlot(r, c)) {
                sf::Color col = sf::Color::White;
                col.a = static_cast<std::uint8_t>(std::round(alpha * 255.f));
                tileSprite.setColor(col);
            } else {
                tileSprite.setColor(sf::Color::White);
            }

            sf::FloatRect spriteGb = tileSprite.getGlobalBounds();

            sf::FloatRect sb = rackSlotBounds(r, static_cast<int>(c));

            float px = sb.position.x + (sb.size.x - spriteGb.size.x) / 2.f;
            float py = sb.position.y + (sb.size.y - spriteGb.size.y) / 2.f;
            tileSprite.setPosition({px, py});

            window.draw(tileSprite);
            drawTileShine(window, tileSprite, t.id);
        }
    }
}

/**
* @brief Draws highlight effects for the moving tile
* @param window Reference to the RenderWindow where the highlights will be drawn
* This function renders highlight effects on the game grid and player's rack
* to indicate potential placement slots for a tile that is currently being moved.
*/
void GamePanel::drawHighlight(sf::RenderWindow& window) {
    if (moving && movingSprite.has_value()) {
        sf::FloatRect spriteGb = movingSprite->getGlobalBounds();
        sf::Vector2f spriteCenterP = movingSprite->getPosition() + sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f);

        sf::Vector2f renderGridSize(static_cast<float>(cols) * slotWidth, static_cast<float>(rows) * slotHeight);
        sf::FloatRect gridSquare(gridPos, renderGridSize);

        // show highlights if sprite inside table
        if (gridSquare.contains(spriteCenterP)) {
            auto nearestSlotP = getSlot(spriteCenterP);
            int slotRow = std::clamp(nearestSlotP.x, 0, rows - 1);
            int slotCol = std::clamp(nearestSlotP.y, 0, cols - 1);

            float horizontalPadding = slotPadding;
            float verticalPadding = slotPadding * ROW_DIST;

            float innerOffX = horizontalPadding * 0.5f;
            float innerOffY = verticalPadding * 0.5f;
            float innerWidth = std::max(1.f, slotWidth - horizontalPadding);
            float innerHeight = std::max(1.f, slotHeight - verticalPadding);

            sf::FloatRect centerSlot = slotBounds(slotRow, slotCol);
            sf::RectangleShape centerSlotSquare({innerWidth, innerHeight});
            centerSlotSquare.setPosition({centerSlot.position.x + innerOffX, centerSlot.position.y + innerOffY});
            centerSlotSquare.setFillColor(sf::Color(255, 255, 255, 200));
            window.draw(centerSlotSquare);

            const int rOffset[4] = {-1, 1, 0, 0};
            const int cOffset[4] = {0, 0, -1, 1};

            // draw offset highlights
            /*for (int i = 0; i < 4; i++) {
                int currRow = slotRow + rOffset[i];
                int currCol = slotCol + cOffset[i];

                if (currRow >= 0 && currRow < rows && currCol >= 0 && currCol < cols) {
                    sf::FloatRect currSlot = slotBounds(currRow, currCol);

                    sf::RectangleShape slotSquare({innerWidth, innerHeight});
                    slotSquare.setPosition({currSlot.position.x + innerOffX, currSlot.position.y + innerOffY});
                    slotSquare.setFillColor(sf::Color(255, 255, 255, 90));
                    window.draw(slotSquare);
                }
            }*/

            return;
        }

        // calculate same for rack
        int currCols = std::max(1, rackCols);

        sf::Vector2f renderRackSize(static_cast<float>(currCols) * rackSlotWidth, static_cast<float>(rackRows) * rackSlotHeight);
        sf::FloatRect rackSquare(rackPos, renderRackSize);

        if (rackSquare.contains(spriteCenterP)) {
            auto nearestSlotP = getRackSlot(spriteCenterP);
            int slotRow = std::clamp(nearestSlotP.x, 0, rackRows - 1);
            int slotCol = std::max(0, nearestSlotP.y);

            float horizontalPadding = rackSlotPadding;
            float verticalPadding = rackSlotPadding * ROW_DIST;

            float innerOffX = horizontalPadding * 0.5f;
            float innerOffY = verticalPadding * 0.5f;
            float innerWidth = std::max(1.f, rackSlotWidth - horizontalPadding);
            float innerHeight = std::max(1.f, rackSlotHeight - verticalPadding);

            sf::FloatRect centerSlot = rackSlotBounds(slotRow, slotCol);
            sf::RectangleShape centerSlotSquare({innerWidth, innerHeight});
            centerSlotSquare.setPosition({centerSlot.position.x + innerOffX, centerSlot.position.y + innerOffY});
            centerSlotSquare.setFillColor(sf::Color(255, 255, 255, 200));
            window.draw(centerSlotSquare);
        }
    }
}

/**
* @brief Draws the turn indicator
* @param window Reference to the RenderWindow where the turn indicator will be drawn
* This function renders the turn indicator on the game panel, displaying the current turn number
* and highlighting whether it is the player's turn.
*/
void GamePanel::drawTurnIndicator(sf::RenderWindow& window) {
    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;
        sf::Color outlineColor = sf::Color::Black;
        float thickness = focused ? 4.0f : 2.0f;

        // Draw filled part first - corners
        sf::CircleShape tl(radius); tl.setFillColor(fillColor); tl.setPosition(sf::Vector2f(x, y)); window.draw(tl);
        sf::CircleShape tr(radius); tr.setFillColor(fillColor); tr.setPosition(sf::Vector2f(x + w - 2 * radius, y)); window.draw(tr);
        sf::CircleShape bl(radius); bl.setFillColor(fillColor); bl.setPosition(sf::Vector2f(x, y + h - 2 * radius)); window.draw(bl);
        sf::CircleShape br(radius); br.setFillColor(fillColor); br.setPosition(sf::Vector2f(x + w - 2 * radius, y + h - 2 * radius)); window.draw(br);

        // Fill sides
        sf::RectangleShape topRect(sf::Vector2f(w - 2 * radius, 2 * radius)); topRect.setFillColor(fillColor); topRect.setPosition(sf::Vector2f(x + radius, y)); window.draw(topRect);
        sf::RectangleShape bottomRect(sf::Vector2f(w - 2 * radius, 2 * radius)); bottomRect.setFillColor(fillColor); bottomRect.setPosition(sf::Vector2f(x + radius, y + h - 2 * radius)); window.draw(bottomRect);
        sf::RectangleShape leftRect(sf::Vector2f(2 * radius, h - 2 * radius)); leftRect.setFillColor(fillColor); leftRect.setPosition(sf::Vector2f(x, y + radius)); window.draw(leftRect);
        sf::RectangleShape rightRect(sf::Vector2f(2 * radius, h - 2 * radius)); rightRect.setFillColor(fillColor); rightRect.setPosition(sf::Vector2f(x + w - 2 * radius, y + radius)); window.draw(rightRect);
    };

    sf::Vector2f position = turnIndicator.position;
    sf::Vector2f size = turnIndicator.size;
    float x = position.x;
    float y = position.y;
    float w = size.x;
    float h = size.y;

    float padding = 6.f;

    roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), false);

    // Middle rectangle (creamy yellow)
    roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}), sf::Color(254, 189, 59), false);

    // Inner rectangle (lighter creamy)
    roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, {w - 4 * padding, h - 4 * padding}), sf::Color(254, 233, 198), false);

    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) return;

    std::ostringstream os;
    os << "Turn " << currentTurn;

    sf::Text txt(*font);
    txt.setString(os.str());
    txt.setCharacterSize(50);

    sf::FloatRect textBounds = txt.getLocalBounds();
    txt.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
           textBounds.position.y + textBounds.size.y / 2.f});
    txt.setPosition({x + w / 2.f, y + h / 2.f});

    if (isPlayerTurn()) {
        txt.setFillColor(sf::Color::Green);
        txt.setOutlineColor(sf::Color::Black);
    } else {
        txt.setFillColor(sf::Color::Black);
        txt.setOutlineColor(sf::Color::White);
    }

    txt.setOutlineThickness(5.f);
    window.draw(txt);
}

/**
* @brief Draws the timer indicator
* @param window Reference to the RenderWindow where the timer indicator will be drawn
* This function renders the timer indicator on the game panel, displaying the remaining time
* for the player's turn and highlighting when the timer is low.
*/
void GamePanel::drawTimerIndicator(sf::RenderWindow& window) {
    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;
        sf::Color outlineColor = sf::Color::Black;
        float thickness = focused ? 4.0f : 2.0f;

        // Draw filled part first - corners
        sf::CircleShape tl(radius); tl.setFillColor(fillColor); tl.setPosition(sf::Vector2f(x, y)); window.draw(tl);
        sf::CircleShape tr(radius); tr.setFillColor(fillColor); tr.setPosition(sf::Vector2f(x + w - 2 * radius, y)); window.draw(tr);
        sf::CircleShape bl(radius); bl.setFillColor(fillColor); bl.setPosition(sf::Vector2f(x, y + h - 2 * radius)); window.draw(bl);
        sf::CircleShape br(radius); br.setFillColor(fillColor); br.setPosition(sf::Vector2f(x + w - 2 * radius, y + h - 2 * radius)); window.draw(br);

        // Fill sides
        sf::RectangleShape topRect(sf::Vector2f(w - 2 * radius, 2 * radius)); topRect.setFillColor(fillColor); topRect.setPosition(sf::Vector2f(x + radius, y)); window.draw(topRect);
        sf::RectangleShape bottomRect(sf::Vector2f(w - 2 * radius, 2 * radius)); bottomRect.setFillColor(fillColor); bottomRect.setPosition(sf::Vector2f(x + radius, y + h - 2 * radius)); window.draw(bottomRect);
        sf::RectangleShape leftRect(sf::Vector2f(2 * radius, h - 2 * radius)); leftRect.setFillColor(fillColor); leftRect.setPosition(sf::Vector2f(x, y + radius)); window.draw(leftRect);
        sf::RectangleShape rightRect(sf::Vector2f(2 * radius, h - 2 * radius)); rightRect.setFillColor(fillColor); rightRect.setPosition(sf::Vector2f(x + w - 2 * radius, y + radius)); window.draw(rightRect);
    };

    sf::Vector2f position = timerIndicator.position;
    sf::Vector2f size = timerIndicator.size;
    float x = position.x;
    float y = position.y;
    float w = size.x;
    float h = size.y;

    float padding = 6.f;

    roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), false);

    // Middle rectangle (creamy yellow)
    roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}), sf::Color(254, 189, 59), false);

    // Inner rectangle (lighter creamy)
    roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, {w - 4 * padding, h - 4 * padding}), sf::Color(254, 233, 198), false);

    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) return;

    int totalSeconds = static_cast<int>(std::ceil(timerRemaining)); // round up so 69.2s shows as 1:09
    if (totalSeconds < 0) totalSeconds = 0;
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;

    std::ostringstream os;
    os << minutes << ":" << std::setw(2) << std::setfill('0') << seconds;

    sf::Text txt(*font);
    txt.setString(os.str());
    txt.setCharacterSize(50);

    sf::FloatRect textBounds = txt.getLocalBounds();
    txt.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
           textBounds.position.y + textBounds.size.y / 2.f});
    txt.setPosition({x + w / 2.f, y + h / 2.f});

    if (lowTimerActive) {
        if (blinkOn) {
            txt.setFillColor(sf::Color::Red);
        } else {
            txt.setFillColor(sf::Color::Black);
        }
    } else {
        txt.setFillColor(sf::Color::Black);
    }

    txt.setOutlineColor(sf::Color::White);
    txt.setOutlineThickness(5.f);
    window.draw(txt);
}

void GamePanel::drawMeldIndicator(sf::RenderWindow& window) {
    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;

        sf::CircleShape tl(radius); tl.setFillColor(fillColor); tl.setPosition({x, y}); window.draw(tl);
        sf::CircleShape tr(radius); tr.setFillColor(fillColor); tr.setPosition({x + w - 2 * radius, y}); window.draw(tr);
        sf::CircleShape bl(radius); bl.setFillColor(fillColor); bl.setPosition({x, y + h - 2 * radius}); window.draw(bl);
        sf::CircleShape br(radius); br.setFillColor(fillColor); br.setPosition({x + w - 2 * radius, y + h - 2 * radius}); window.draw(br);

        sf::RectangleShape topRect({w - 2 * radius, 2 * radius}); topRect.setFillColor(fillColor); topRect.setPosition({x + radius, y}); window.draw(topRect);
        sf::RectangleShape bottomRect({w - 2 * radius, 2 * radius}); bottomRect.setFillColor(fillColor); bottomRect.setPosition({x + radius, y + h - 2 * radius}); window.draw(bottomRect);
        sf::RectangleShape leftRect({2 * radius, h - 2 * radius}); leftRect.setFillColor(fillColor); leftRect.setPosition({x, y + radius}); window.draw(leftRect);
        sf::RectangleShape rightRect({2 * radius, h - 2 * radius}); rightRect.setFillColor(fillColor); rightRect.setPosition({x + w - 2 * radius, y + radius}); window.draw(rightRect);
    };

    sf::Vector2f position = meldIndicator.position;
    sf::Vector2f size = meldIndicator.size;
    float x = position.x;
    float y = position.y;
    float w = size.x;
    float h = size.y;

    float padding = 6.f;

    roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), false);
    roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}), sf::Color(254, 189, 59), false);
    roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, {w - 4 * padding, h - 4 * padding}), sf::Color(254, 233, 198), false);

    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) return;

    sf::Text txt(*font);
    txt.setString("Meld");
    txt.setCharacterSize(50);

    sf::FloatRect textBounds = txt.getLocalBounds();
    txt.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
                   textBounds.position.y + textBounds.size.y / 2.f});
    txt.setPosition({x + w / 2.f, y + h / 2.f});

    txt.setFillColor(initialMeldDone ? sf::Color::Green : sf::Color::Red);
    txt.setOutlineColor(sf::Color::Black);
    txt.setOutlineThickness(5.f);

    window.draw(txt);
}

/**
* @brief Draws the player avatars
* @param window Reference to the RenderWindow where the avatars will be drawn
* This function renders the player avatars on the game panel, displaying their usernames
* and highlighting the avatar of the player whose turn it currently is.
*/
void GamePanel::drawAvatars(sf::RenderWindow& window) {
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) return;

    const std::size_t nRaw = std::min(avatars.size(), MAX_AVATARS);
    if (nRaw == 0) return;

    std::size_t nLayout = nRaw;
    if (nLayout <= 2) nLayout = 3;

    const float x = 168.f;
    const float topY = 200.f;
    float bottomY = 750.f;

    if (nLayout == 4) bottomY = 800.f;
    if (nLayout == 5) bottomY = 850.f;

    const float height = bottomY - topY;
    const float step = (nLayout <= 1) ? 0.f : (height / static_cast<float>(nLayout - 1));

    float scaleFactor = step / 300.f;
    scaleFactor = std::clamp(scaleFactor, 0.5f, 1.0f);

    const float baseAvatarScale = 0.25f;
    const float avatarScale = baseAvatarScale * scaleFactor;

    const int usernameSize = std::max(22, static_cast<int>(std::round(50.f * scaleFactor)));
    const int rackCountSize = std::max(28, static_cast<int>(std::round(60.f * scaleFactor)));

    const float usernameOffset = 135.f * scaleFactor;
    const float rackCountOffset = 52.f * scaleFactor;

    const float outlineThickness = std::max(2.f, 3.f * scaleFactor);

    const float avatarYOffset = 42.f * scaleFactor;

    const sf::Texture* refTexture = uiController.imageManager.getTexture(
        uiController.imageManager.getIdFromFilename("avatar2.png"));
    if (!refTexture) return;

    float avatarHalfHeight = (static_cast<float>(refTexture->getSize().y) * avatarScale) * 0.5f;

    const float containerTop = topY - 135.f - (static_cast<float>(refTexture->getSize().y) * baseAvatarScale * 0.5f);
    const float containerBottom = bottomY + 45.f + (static_cast<float>(refTexture->getSize().y) * baseAvatarScale *
        0.5f);

    const float groupTop = topY - usernameOffset - avatarHalfHeight;
    const float groupBottom = (topY + step * (static_cast<float>(nLayout - 1))) + rackCountOffset + avatarHalfHeight;

    const float containerMid = (containerTop + containerBottom) * 0.5f;
    const float groupMid = (groupTop + groupBottom) * 0.5f;

    float yShift = containerMid - groupMid;

    if (nLayout >= 4) {
        const float t = (static_cast<float>(nLayout) - 3.f) / (5.f - 3.f);
        yShift -= 50.f * std::clamp(t, 0.f, 1.f);
    }

    for (std::size_t i = 0; i < nRaw; i++) {
        const AvatarInfo& currAvatar = avatars[i];

        const float y = (topY + step * static_cast<float>(i)) + yShift;

        const sf::Texture* texture = uiController.imageManager.getTexture(
            uiController.imageManager.getIdFromFilename(currAvatar.textureName));
        if (!texture) return;

        sf::Sprite sprite(*texture);

        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        sprite.setOrigin({textureX / 2.f, textureY / 2.f});
        sprite.setScale({avatarScale, avatarScale});
        sprite.setPosition({x, y});

        window.draw(sprite);

        // draw username
        sf::Text nameTxt(*font);
        nameTxt.setString(currAvatar.username);
        nameTxt.setCharacterSize(usernameSize);

        sf::FloatRect textBounds = nameTxt.getLocalBounds();
        nameTxt.setOrigin({
            textBounds.position.x + textBounds.size.x / 2.f,
            textBounds.position.y + textBounds.size.y / 2.f
        });
        nameTxt.setPosition({x, y - usernameOffset});

        const bool isTurn = (currAvatar.id == currentPlayerIdTurn);

        if (isTurn) {
            nameTxt.setFillColor(sf::Color::Green);
            nameTxt.setOutlineColor(sf::Color::Black);
        }
        else {
            nameTxt.setFillColor(sf::Color::Black);
            nameTxt.setOutlineColor(sf::Color::White);
        }

        nameTxt.setOutlineThickness(outlineThickness);
        window.draw(nameTxt);

        // player avatar icon
        float avatarSize = 50.f;
        float avatarCenterX = x;
        float avatarCenterY = y - avatarYOffset;

        if (!currAvatar.avatarTexture.empty()) {
            const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename(currAvatar.avatarTexture));

            if (tex) {
                sf::Sprite avatarSprite(*tex);

                float scaleX = avatarSize / static_cast<float>(tex->getSize().x);
                float scaleY = avatarSize / static_cast<float>(tex->getSize().y);
                avatarSprite.setScale({scaleX, scaleY});

                avatarSprite.setOrigin({static_cast<float>(tex->getSize().x) * 0.5f, static_cast<float>(tex->getSize().y) * 0.5f});
                avatarSprite.setPosition({avatarCenterX, avatarCenterY});

                window.draw(avatarSprite);

                sf::RectangleShape avatarBorder({avatarSize, avatarSize});
                avatarBorder.setOrigin({avatarSize * 0.5f, avatarSize * 0.5f});
                avatarBorder.setPosition({avatarCenterX, avatarCenterY});
                avatarBorder.setFillColor(sf::Color::Transparent);
                avatarBorder.setOutlineColor(sf::Color::Black);
                avatarBorder.setOutlineThickness(2.f);

                window.draw(avatarBorder);
            }
        }

        // draw rack count
        sf::Text rackTxt(*font);
        rackTxt.setString(std::to_string(currAvatar.rackCount));
        rackTxt.setCharacterSize(rackCountSize);

        sf::FloatRect rackTextBounds = rackTxt.getLocalBounds();
        rackTxt.setOrigin({
            rackTextBounds.position.x + rackTextBounds.size.x / 2.f,
            rackTextBounds.position.y + rackTextBounds.size.y / 2.f
        });
        rackTxt.setPosition({x, y + rackCountOffset});
        rackTxt.setFillColor(sf::Color::Black);
        rackTxt.setOutlineColor(sf::Color::White);
        rackTxt.setOutlineThickness(outlineThickness);
        window.draw(rackTxt);
    }
}

/**
* @brief Draws the server paused game overlay
* @param window Reference to the RenderWindow where the overlay will be drawn
* This function renders an overlay indicating that the game has been paused by the server,
* dimming the screen and displaying a message.
*/
void GamePanel::drawServerPausedGame(sf::RenderWindow& window) {
    sf::RectangleShape darken(sf::Vector2f(1920.f, 1080.f));
    darken.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(darken);

    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) return;

    sf::Text txt(*font);
    txt.setString("SERVER PAUSED GAME");
    txt.setCharacterSize(100);

    sf::FloatRect textBounds = txt.getLocalBounds();
    txt.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
           textBounds.position.y + textBounds.size.y / 2.f});
    txt.setPosition({960.f, 540.f});
    txt.setFillColor(sf::Color::Black);
    txt.setOutlineColor(sf::Color::White);
    txt.setOutlineThickness(8.f);
    window.draw(txt);

    int secs = static_cast<int>(std::ceil(std::max(0.f, serverPauseCountdown)));

    sf::Text cd(*font);
    cd.setCharacterSize(60);
    cd.setString("Waiting for reconnect... " + std::to_string(secs) + "s");

    sf::FloatRect cdBounds = cd.getLocalBounds();
    cd.setOrigin({cdBounds.position.x + cdBounds.size.x / 2.f,
                  cdBounds.position.y + cdBounds.size.y / 2.f});
    cd.setPosition({960.f, 630.f});
    cd.setFillColor(sf::Color::Yellow);
    cd.setOutlineColor(sf::Color::Black);
    cd.setOutlineThickness(6.f);
    window.draw(cd);
}

/**
* @brief Draws the pause menu overlay
* @param window Reference to the RenderWindow where the pause menu will be drawn
* This function renders an overlay indicating that the game is paused,
* dimming the screen and displaying pause menu options.
*/
void GamePanel::drawPauseMenu(sf::RenderWindow& window) {
    sf::RectangleShape darken(sf::Vector2f(1920.f, 1080.f));
    darken.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(darken);

    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) return;

    sf::Text txt(*font);
    txt.setString("Paused");
    txt.setCharacterSize(100);

    sf::FloatRect textBounds = txt.getLocalBounds();
    txt.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
           textBounds.position.y + textBounds.size.y / 2.f});
    txt.setPosition({960.f, 300.f});
    txt.setFillColor(sf::Color::Black);
    txt.setOutlineColor(sf::Color::White);
    txt.setOutlineThickness(5.f);
    window.draw(txt);

    resumeButton->draw(window);
    leaveButton->draw(window);
}

/**
* @brief Draws the table flash effect
* @param window Reference to the RenderWindow where the table flash will be drawn
*/
void GamePanel::drawTableFlash(sf::RenderWindow& window) {
    if (!validationTableFlash.has_value()) return;

    float t = validationTableFlash->clock.getElapsedTime().asSeconds();
    float progress = std::clamp(t / validationTableFlash->duration, 0.f, 1.f);

    float alphaFlash = validationTableFlash->peakAlpha * (1.f - progress);
    if (alphaFlash <= 0.f) return;

    auto alpha = static_cast<std::uint8_t>(std::round(alphaFlash));

    sf::Color flashColor = validationTableFlash->color;
    flashColor.a = alpha;

    float horizontalPadding = slotPadding;
    float verticalPadding   = slotPadding * ROW_DIST;

    float innerOffX   = horizontalPadding * 0.5f;
    float innerOffY   = verticalPadding * 0.5f;
    float innerWidth  = std::max(1.f, slotWidth  - horizontalPadding);
    float innerHeight = std::max(1.f, slotHeight - verticalPadding);

    // Highlight ALL slots in the table grid
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            sf::FloatRect sb = slotBounds(r, c);

            sf::RectangleShape rect({innerWidth, innerHeight});
            rect.setPosition({sb.position.x + innerOffX, sb.position.y + innerOffY});
            rect.setFillColor(flashColor);
            window.draw(rect);
        }
    }
}

/**
* @brief Draws the shine effect on a tile
* @param window Reference to the RenderWindow where the tile shine will be drawn
* @param tileSprite The sprite of the tile to apply the shine effect to
* @param tileId The unique identifier of the tile
*/
void GamePanel::drawTileShine(sf::RenderWindow& window, const sf::Sprite& tileSprite, const std::string& tileId) {
    if (tileId.empty()) return;

    auto& st = tileShines[tileId];
    st.lastFrame = shineFrameCounter;

    if (!st.active && dist01(shineRD) < 0.001f) {
        st.active = true;
        st.elapsed = 0.f;

        st.duration = 0.55f + dist01(shineRD) * 0.45f;
    }

    if (!st.active) return;

    sf::FloatRect gb = tileSprite.getGlobalBounds();
    if (gb.size.x <= 1.f || gb.size.y <= 1.f) return;

    const unsigned int width = std::max(1u, static_cast<unsigned int>(std::ceil(gb.size.x)));
    const unsigned int height = std::max(1u, static_cast<unsigned int>(std::ceil(gb.size.y)));

    if (shineRTSize.x != width || shineRTSize.y != height) {
        shineRTSize = {width, height};

        shineRT = sf::RenderTexture({width, height});
    }

    const float progress = clamp01(st.elapsed / st.duration);

    // swipe from left to right
    const float startX = -0.6f * static_cast<float>(width);
    const float endX   =  1.6f * static_cast<float>(width);
    const float x = lerp(startX, endX, progress);
    const float y = 0.5f * static_cast<float>(height);


    const float thickness = std::max(6.f, static_cast<float>(width) * 0.12f);
    const float length    = static_cast<float>(height) * 2.2f;

    // fade in and out
    const float fade = std::sin(progress * 3.14159265f);
    const auto alpha = static_cast<std::uint8_t>(std::round(120.f * fade));

    shineRT.clear(sf::Color(0, 0, 0, 0));

    sf::RectangleShape bar({thickness, length});
    bar.setOrigin({thickness * 0.5f, length * 0.5f});
    bar.setPosition({x, y});
    bar.setRotation(sf::degrees(45.f));
    bar.setFillColor(sf::Color(255, 255, 255, alpha));

    shineRT.draw(bar);
    shineRT.display();

    sf::Sprite overlay(shineRT.getTexture());
    overlay.setPosition(gb.position);

    // use additive blending
    window.draw(overlay, sf::RenderStates(sf::BlendAdd));
}




// MAIN DRAW FUNCTION
/**
* @brief Draws the entire game panel
* @param window Reference to the RenderWindow where the game panel will be drawn
* This function orchestrates the drawing of all components of the game panel,
* including the background, buttons, grid, table, rack, indicators, avatars,
* chat overlay, moving tile, and any active overlays such as pause menus or server pause notifications
*/
void GamePanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    drawBackground(window);

    //returnButton->draw(window);
    sortNumberButton->draw(window);
    sortColorButton->draw(window);
    endTurnButton->draw(window);
    resetTableButton->draw(window);
    chatButton->draw(window);

    drawGrid(window);

    drawShockwave(window);

    drawTableFlash(window);

    drawHighlight(window);

    drawTable(window);

    drawRack(window);

    drawTurnIndicator(window);

    drawTimerIndicator(window);

    drawMeldIndicator(window);

    drawAvatars(window);

    uiController.getChatOverlay().draw(window, 250, 895);

    // draw moving tile
    if (moving && movingSprite.has_value()) {
        window.draw(*movingSprite);
        drawTileShine(window, *movingSprite, movingTile.id);
    }

    if (serverPausedGame) {
        drawServerPausedGame(window);
    }

    if (pauseMenuOpen) {
        drawPauseMenu(window);
    }
}

/**
* @brief Builds the row tile sets for a specific row
* @param row The row index for which to build the tile sets
* @return A vector of RowTs structures representing the tile sets in the specified row
*/
std::vector<GamePanel::RowTs> GamePanel::buildRowTs(int row) const {
    std::vector<RowTs> rowSets;
    rowSets.reserve(tableSets.size());

    for (const auto &ts : tableSets) {
        int rowTs = ts.position / POS_MULT;
        if (rowTs != row) continue;

        RowTs t;
        t.id = ts.id;
        t.tiles = ts.tiles;
        t.startCol = ts.position % POS_MULT;
        t.row = rowTs;

        rowSets.push_back(std::move(t));
    }

    std::sort(rowSets.begin(), rowSets.end(), [](const RowTs &a, const RowTs &b){
        return a.startCol < b.startCol;
    });

    return rowSets;
}

/**
* @brief Rebuilds the table sets for a specific row
* @param row The row index for which to rebuild the table sets
* @param rowSets A vector of RowTs structures representing the new tile sets for the specified row
*/
void GamePanel::rebuildTable(int row, const std::vector<RowTs>& rowSets) {
    std::vector<rummikub::common::TableSet> restTable;
    restTable.reserve(tableSets.size());

    for (const auto &ts : tableSets) {
        int r = ts.position / POS_MULT;
        if (r != row) restTable.push_back(ts);
    }

    for (const auto &t : rowSets) {
        rummikub::common::TableSet ts;

        ts.id = t.id;
        ts.tiles = t.tiles;
        ts.position = t.row * POS_MULT + t.startCol;
        ts.type = rummikub::common::TableSetType::GROUP;
        restTable.push_back(ts);
    }

    tableSets.swap(restTable);
}

/**
* @brief Sorts the table sets based on their position
* @param sets A vector of TableSet structures to be sorted
*/
static void sortTableSets(std::vector<rummikub::common::TableSet> &sets) {
    std::sort(sets.begin(), sets.end(), [](const rummikub::common::TableSet &a, const rummikub::common::TableSet &b) {
        return a.position < b.position;
    });
}

/**
* @brief Finds the tile set that contains a specific column
* @param rowSets A vector of RowTs structures representing the tile sets in a row
* @param col The column index to search for
* @return The index of the tile set containing the column, or -1 if not found
*/
int GamePanel::findTileSet(const std::vector<RowTs>& rowSets, int col) const {
    for (size_t i = 0; i < rowSets.size(); i++) {
        int s = rowSets[i].startCol;
        int e = s + static_cast<int>(rowSets[i].tiles.size()) - 1;

        if (col >= s && col <= e) return static_cast<int>(i);
    }

    return -1;
}

/**
* @brief Finds the left neighboring tile set for a specific column
* @param rowSets A vector of RowTs structures representing the tile sets in a row
* @param col The column index to search for the left neighbor
* @return The index of the left neighboring tile set, or -1 if not found
*/
int GamePanel::findLeftSet(const std::vector<RowTs>& rowSets, int col) const {
    for (int i = static_cast<int>(rowSets.size()) - 1; i >= 0; i--) {
        int s = rowSets[i].startCol;
        int e = s + static_cast<int>(rowSets[i].tiles.size()) - 1;

        if (e == col - 1) return i;
        if (e < col - 1) break;
    }

    return -1;
}

/**
* @brief Finds the right neighboring tile set for a specific column
* @param rowSets A vector of RowTs structures representing the tile sets in a row
* @param col The column index to search for the right neighbor
* @return The index of the right neighboring tile set, or -1 if not found
*/
int GamePanel::findRightSet(const std::vector<RowTs>& rowSets, int col) const {
    for (int i = 0; i < rowSets.size(); i++) {
        int s = rowSets[i].startCol;

        if (s == col + 1) return i;
        if (s > col + 1) break;
    }

    return -1;
}

/**
* @brief Adjusts the starting columns of tile sets to ensure proper spacing
* @param rowSets A vector of RowTs structures representing the tile sets in a row
*/
void GamePanel::adjustRowTs(std::vector<RowTs>& rowSets) const {
    std::sort(rowSets.begin(), rowSets.end(), [](const RowTs &a, const RowTs &b){
        return a.startCol < b.startCol;
    });

    if (!rowSets.empty()) {
        rowSets[0].startCol = std::max(0, rowSets[0].startCol);
    }

    // ensure at least one empty slot between nodes
    for (size_t i = 1; i < rowSets.size(); i++) {
        int prevEnd = rowSets[i - 1].startCol + static_cast<int>(rowSets[i - 1].tiles.size()) - 1;
        int minStart = prevEnd + 2;
        if (rowSets[i].startCol < minStart) {
            rowSets[i].startCol = minStart;
        }
    }
}

/**
* @brief Gets the maximum column index occupied by tile sets in a row
* @param rowSets A vector of RowTs structures representing the tile sets in a row
* @return The maximum column index occupied by the tile sets, or -1 if none
*/
int GamePanel::getRowMaxCol(const std::vector<RowTs>& rowSets) const {
    int maxCol = -1;

    for (const auto &ts : rowSets) {
        if (ts.tiles.empty()) continue;
        int endCol = ts.startCol + static_cast<int>(ts.tiles.size()) - 1;
        if (endCol > maxCol) maxCol = endCol;
    }

    return maxCol;
}

/**
* @brief Removes a tile from a table set and adjusts the table sets accordingly
* @param setIdx The index of the table set from which to remove the tile
* @param indexInTs The index of the tile within the table set to be removed
*/
void GamePanel::removeTile(int setIdx, int indexInTs) {
    if (setIdx < 0 || setIdx >= static_cast<int>(tableSets.size())) return;
    if (indexInTs < 0 || indexInTs >= static_cast<int>(tableSets[setIdx].tiles.size())) return;

    auto currTs = tableSets[setIdx];

    std::vector<rummikub::common::Tile> leftTiles(currTs.tiles.begin(), currTs.tiles.begin() + indexInTs);
    std::vector<rummikub::common::Tile> rightTiles;

    if (indexInTs + 1 <= static_cast<int>(currTs.tiles.size()) - 1) {
        rightTiles.assign(currTs.tiles.begin() + indexInTs + 1, currTs.tiles.end());
    }

    int rowTs = currTs.position / POS_MULT;
    int colTs = currTs.position % POS_MULT;

    // split left
    if (!leftTiles.empty()) {
        tableSets[setIdx].tiles = std::move(leftTiles);
    } else {
        tableSets.erase(tableSets.begin() + setIdx);
    }

    // split right
    if (!rightTiles.empty()) {
        rummikub::common::TableSet rightTs;

        rightTs.id = currTs.id + "_r";
        rightTs.tiles = std::move(rightTiles);
        rightTs.position = rowTs * POS_MULT + (colTs + indexInTs + 1);
        rightTs.type = currTs.type;

        int insertP = std::min(setIdx + 1, static_cast<int>(tableSets.size()));
        tableSets.insert(tableSets.begin() + insertP, rightTs);
    }

    sortTableSets(tableSets);
}

/**
* @brief Places a tile on the game panel at a specified row and column
* @param row The row index where the tile should be placed
* @param col The column index where the tile should be placed
* @param tile The tile to be placed
* @return True if the tile was successfully placed, false otherwise
*/
bool GamePanel::placeTile(int row, int col, const rummikub::common::Tile& tile) {
    if (row < 0 || row >= rows) return false;
    if (col < 0) col = 0;

    ensureSpace(col + 3);

    // build table sets that belong to this row
    std::vector<RowTs> rowSets = buildRowTs(row);
    int localTsIdx = findTileSet(rowSets, col);


    // scenario 1: slot is empty
    if (localTsIdx < 0) {
        int leftIdx = findLeftSet(rowSets, col);
        int rightIdx = findRightSet(rowSets, col);

        // no neighbors
        if (leftIdx < 0 && rightIdx < 0) {
            RowTs newTs;
            newTs.id = "set_" + tile.id;
            newTs.tiles = {tile};
            newTs.startCol = col;
            newTs.row = row;
            rowSets.push_back(std::move(newTs));
        }
        // left neighbor
        else if (leftIdx >= 0 && rightIdx < 0) {
            rowSets[leftIdx].tiles.push_back(tile);
        }
        // right neighbor
        else if (leftIdx < 0 && rightIdx >= 0) {
            rowSets[rightIdx].tiles.insert(rowSets[rightIdx].tiles.begin(), tile);
            rowSets[rightIdx].startCol = col;
        }
        // both neighbors, move them away
        else {
            rowSets[leftIdx].startCol = std::max(0, rowSets[leftIdx].startCol - 1);
            rowSets[rightIdx].startCol = rowSets[rightIdx].startCol + 1;

            RowTs newTs;
            newTs.id = "set_" + tile.id;
            newTs.tiles = {tile};
            newTs.startCol = col;
            newTs.row = row;
            rowSets.push_back(std::move(newTs));
        }

        adjustRowTs(rowSets);

        int lastCol = getRowMaxCol(rowSets);

        if (lastCol >= cols) {
            int oldCols = cols;

            ensureSpace(lastCol);

            if (cols > oldCols && lastCol < cols) {

            } else if (lastCol >= cols) {
                int maxAllowed = cols - 1;
                int overflow = lastCol - maxAllowed;

                int minStartCol = std::numeric_limits<int>::max();

                for (const auto& ts : rowSets) {
                    if (!ts.tiles.empty() && ts.startCol < minStartCol) {
                        minStartCol = ts.startCol;
                    }
                }

                if (minStartCol == std::numeric_limits<int>::max()) {
                    minStartCol = 0;
                }

                int shift = std::min(overflow, minStartCol);

                if (shift > 0) {
                    for (auto& ts : rowSets) {
                        ts.startCol -= shift;
                    }
                    lastCol = getRowMaxCol(rowSets);
                }

                if (lastCol >= cols) {
                    uiController.setNotificationColor(sf::Color::Red);
                    uiController.displayNotification("Not enough space in row!");
                    return false;
                }
            }
        }

        rebuildTable(row, rowSets);
        ensureSpace(col + 1);
        shrinkSpace();
        sortTableSets(tableSets);
        createShockwave(row, col, tile.color);
        sendTableState();
        return true;
    }

    // scenario 2: slot is occupied, split between left, middle and right table set
    RowTs currTs = rowSets[localTsIdx];

    int localTileIdx = col - currTs.startCol;
    localTileIdx = std::clamp(localTileIdx, 0, static_cast<int>(currTs.tiles.size()) - 1);

    std::vector<rummikub::common::Tile> leftTiles;
    if (localTileIdx > 0) leftTiles.assign(currTs.tiles.begin(), currTs.tiles.begin() + localTileIdx);

    std::vector<rummikub::common::Tile> rightTiles;
    rightTiles.assign(currTs.tiles.begin() + localTileIdx, currTs.tiles.end());

    std::vector<RowTs> newRowSets;
    newRowSets.reserve(rowSets.size());
    for (size_t i = 0; i < rowSets.size(); i++) {
        if (static_cast<int>(i) == localTsIdx) continue; // skip current table set
        newRowSets.push_back(rowSets[i]);
    }

    if (!leftTiles.empty()) {
        RowTs leftTs;
        leftTs.id = currTs.id + "_l";
        leftTs.tiles = leftTiles;
        leftTs.startCol = std::max(0, currTs.startCol - 1);
        leftTs.row = row;
        newRowSets.push_back(std::move(leftTs));
    }

    RowTs midTs;
    midTs.id = "set_" + tile.id;
    midTs.tiles = {tile};
    midTs.startCol = col;
    midTs.row = row;
    newRowSets.push_back(std::move(midTs));

    if (!rightTiles.empty()) {
        RowTs rightTs;
        rightTs.id = currTs.id + "_r";
        rightTs.tiles = rightTiles;
        rightTs.startCol = col + 2;
        rightTs.row = row;
        newRowSets.push_back(std::move(rightTs));
    }

    adjustRowTs(newRowSets);

    int lastCol = getRowMaxCol(newRowSets);

    if (lastCol >= cols) {
        int oldCols = cols;

        ensureSpace(lastCol);

        if (cols > oldCols && lastCol < cols) {

        } else if (lastCol >= cols) {
            int maxAllowed = cols - 1;
            int overflow = lastCol - maxAllowed;

            int minStartCol = std::numeric_limits<int>::max();

            for (const auto& ts : newRowSets) {
                if (!ts.tiles.empty() && ts.startCol < minStartCol) {
                    minStartCol = ts.startCol;
                }
            }

            if (minStartCol == std::numeric_limits<int>::max()) {
                minStartCol = 0;
            }

            int shift = std::min(overflow, minStartCol);

            if (shift > 0) {
                for (auto& ts : newRowSets) {
                    ts.startCol -= shift;
                }
                lastCol = getRowMaxCol(newRowSets);
            }

            if (lastCol >= cols) {
                uiController.setNotificationColor(sf::Color::Red);
                uiController.displayNotification("Not enough space in row!");
                return false;
            }
        }
    }


    rebuildTable(row, newRowSets);
    ensureSpace(col + 1);
    shrinkSpace();
    sortTableSets(tableSets);
    createShockwave(row, col, tile.color);
    sendTableState();
    return true;
}

/**
* @brief Removes a tile from the player's rack at a specified row and column
* @param row The row index from which to remove the tile
* @param col The column index from which to remove the tile
*/
void GamePanel::removeRackTile(int row, int col) {
    if (row < 0 || row >= rackRows) return;
    if (col < 0 || col >= static_cast<int>(rackTiles[row].size())) return;

    rackTiles[row][col] = std::nullopt;

    computeRackDimensions();
    computeRackPos();
}

/**
* @brief Places a tile on the player's rack at a specified row and column
* @param row The row index where the tile should be placed
* @param col The column index where the tile should be placed
* @param tile The tile to be placed
*/
void GamePanel::placeRackTile(int row, int col, const rummikub::common::Tile& tile) {
    if (row < 0 || row >= rackRows) return;
    if (col < 0) col = 0;

    int maxCols = std::max(1, static_cast<int>(std::floor(gridSize.x / minSlotSize)));

    if (col >= maxCols) col = maxCols - 1;

    if (col >= static_cast<int>(rackTiles[row].size())) {
        int newSize = std::min(col + 1, maxCols);
        rackTiles[row].resize(newSize, std::nullopt);
        rackTiles[row][col] = tile;
    } else {
        // if slot empty
        if (!rackTiles[row][col].has_value()) {
            rackTiles[row][col] = tile;
        } else {
            int emptyIdx = -1;
            int currentSize = static_cast<int>(rackTiles[row].size());
            int searchLimit = std::min(maxCols, std::max(currentSize, col + 1));

            for (int i = col + 1; i < searchLimit; i++) {
                if (i >= currentSize) {
                    emptyIdx = i;
                    break;
                }
                if (!rackTiles[row][i].has_value()) {
                    emptyIdx = i;
                    break;
                }
            }

            if (emptyIdx != -1) {
                if (emptyIdx >= currentSize) {
                    rackTiles[row].resize(emptyIdx + 1, std::nullopt);
                    currentSize = emptyIdx + 1;
                }

                for (int i = emptyIdx; i > col; i--) {
                    rackTiles[row][i] = rackTiles[row][i - 1];
                }
                rackTiles[row][col] = tile;
            } else {
                // no space on the right, check left
                int emptyLeft = -1;
                for (int i = col - 1; i >= 0; i--) {
                    if (!rackTiles[row][i].has_value()) {
                        emptyLeft = i;
                        break;
                    }
                }

                if (emptyLeft != -1) {
                    for (int i = emptyLeft; i < col; i++) {
                        rackTiles[row][i] = rackTiles[row][i + 1];
                    }
                    rackTiles[row][col] = tile;
                } else {
                    rummikub::common::Tile displacedTile = *rackTiles[row][col];
                    bool placedDisplaced = false;

                    for (int r = 0; r < rackRows && !placedDisplaced; r++) {
                        if (r == row) continue;

                        int otherRowSize = static_cast<int>(rackTiles[r].size());
                        int otherRowLimit = std::min(maxCols, otherRowSize);

                        // look for free slots
                        for (int c = 0; c < otherRowLimit; c++) {
                            if (c < otherRowSize && !rackTiles[r][c].has_value()) {
                                rackTiles[r][c] = displacedTile;
                                placedDisplaced = true;
                                break;
                            }
                        }

                        // if no empty slots but row can grow
                        if (!placedDisplaced && otherRowSize < maxCols) {
                            rackTiles[r].resize(otherRowSize + 1, std::nullopt);
                            rackTiles[r][otherRowSize] = displacedTile;
                            placedDisplaced = true;
                        }
                    }

                    rackTiles[row][col] = tile;
                }
            }
        }
    }

    if (static_cast<int>(rackTiles[row].size()) < rackMinCols) {
        rackTiles[row].resize(rackMinCols, std::nullopt);
    }

    computeRackDimensions();
    computeRackPos();
    ensureSpace(col + 1);
    shrinkSpace();
    sendTableState();
}

/**
* @brief Adjusts the number of rows based on the current number of columns
* @param currCols The current number of columns
* @return The adjusted number of rows
*/
static int adjustRowsBasedOnCols(int currCols) {
    int res = BASE_ROWS;

    if (currCols >= 19) res++;
    if (currCols >= 23) res++;
    if (currCols >= 26) res++;

    return res;
}

/**
* @brief Ensures there is enough space in the grid for a specific column
* @param col The column index that needs to be accommodated
*/
void GamePanel::ensureSpace(int col) {
    if (col < 0) return;

    if (col < cols) return;

    int neededCols = col + 1;

    int maxCols = std::max(1, static_cast<int>(std::floor(gridSize.x / minSlotSize)));

    int newCols = std::min(neededCols, maxCols);

    if (newCols == cols) {
        slotWidth  = gridSize.x / static_cast<float>(cols);
        slotHeight = gridSize.y / static_cast<float>(rows);

        slotWidth  = std::max(slotWidth, minSlotSize);
        slotHeight = std::max(slotHeight, minSlotSize);

        if (const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_b.png"))) {
            tileScale = adjustTileScale(tex);
        }
        return;
    }

    cols = newCols;

    rows = adjustRowsBasedOnCols(cols);

    slotWidth  = gridSize.x / static_cast<float>(cols);
    slotHeight = gridSize.y / static_cast<float>(rows);

    slotWidth  = std::max(slotWidth, minSlotSize);
    slotHeight = std::max(slotHeight, minSlotSize);

    if (const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_b.png"))) {
        tileScale = adjustTileScale(tex);
    }
}

/// @brief Shrinks the grid space if there is excess unused space
void GamePanel::shrinkSpace() {
    int maxUsedCol = -1;
    int maxUsedRow = -1;

    for (const auto &ts: tableSets) {
        int colTs = ts.position % POS_MULT;
        maxUsedCol = std::max(maxUsedCol, colTs + static_cast<int>(ts.tiles.size()));

        int rowTs = ts.position / POS_MULT;
        maxUsedRow = std::max(maxUsedRow, rowTs);
    }

    int newCols = std::max(minCols, maxUsedCol + 1);

    if (maxUsedRow >= 6) newCols = std::max(newCols, 19);
    if (maxUsedRow >= 7) newCols = std::max(newCols, 23);
    if (maxUsedRow >= 8) newCols = std::max(newCols, 26);

    if (newCols < cols) {
        cols = newCols;

        rows = adjustRowsBasedOnCols(cols);

        slotWidth  = gridSize.x / static_cast<float>(cols);
        slotHeight = gridSize.y / static_cast<float>(rows);

        slotWidth  = std::max(slotWidth, minSlotSize);
        slotHeight = std::max(slotHeight, minSlotSize);

        if (const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_b.png"))) {
            tileScale = adjustTileScale(tex);
        }

        computeRackPos();
    }
}

/**
* @brief Determines the ordering of tile colors for sorting
* @param c The tile color to evaluate
* @return An integer representing the order of the color
*/
static int colorOrdering(rummikub::common::TileColor c) {
    using TC = rummikub::common::TileColor;

    switch (c) {
        case TC::BLACK: return 0;
        case TC::RED:  return 1;
        case TC::BLUE: return 2;
        case TC::YELLOW: return 3;
        default: return 4;
    }
}

/// @brief Sorts the player's rack tiles by number
void GamePanel::sortRackByNumber() {
    std::vector<rummikub::common::Tile> tiles;

    for (int r = 0; r < rackRows; r++) {
        for (auto &c : rackTiles[r]) {
            if (c.has_value()) tiles.push_back(*c);
        }
    }

    // sort normal tiles first, special tiles at the end
    auto compareTiles = [](const rummikub::common::Tile &a, const rummikub::common::Tile &b) {
        if (a.isJoker != b.isJoker) return !a.isJoker;

        if (!a.isJoker) {
            if (a.number != b.number) return a.number < b.number;

            int orderA = colorOrdering(a.color);
            int orderB = colorOrdering(b.color);

            return orderA < orderB;
        }

        bool isABlack = a.id.find("black") != std::string::npos;
        bool isBBlack = b.id.find("black") != std::string::npos;

        // black joker before red joker
        if (isABlack != isBBlack) return isABlack;

        return a.id < b.id;
    };

    std::sort(tiles.begin(), tiles.end(), compareTiles);

    // distribute tiles evenly
    int totalTiles = static_cast<int>(tiles.size());
    int totalRow = totalTiles / rackRows;
    int remTiles = totalTiles % rackRows;

    int maxCols = std::max(1, static_cast<int>(std::floor(gridSize.x / minSlotSize)));

    int currIdx = 0;

    for (int r = 0; r < rackRows; r++) {
        int wantTiles = totalRow + (r < remTiles ? 1 : 0);

        int newCols = std::max(rackMinCols, wantTiles + 1);
        newCols = std::min(newCols, maxCols);

        rackTiles[r].assign(newCols, std::nullopt);

        int limit = std::max(0, newCols - 1);

        for (int c = 0; c < limit && currIdx < totalTiles; c++) {
            rackTiles[r][c] = tiles[currIdx++];
        }

        if (!rackTiles[r].empty()) rackTiles[r].back() = std::nullopt;
    }

    // extra check for any left
    for (int r = 0; r < rackRows && currIdx < totalTiles; r++) {
        int limit = std::max(0, static_cast<int>(rackTiles[r].size()) - 1);
        for (int c = 0; c < limit && currIdx < totalTiles; c++) {
            if (!rackTiles[r][c].has_value()) {
                rackTiles[r][c] = tiles[currIdx++];
            }
        }
    }

    computeRackDimensions();
    computeRackPos();
}

/// @brief Sorts the player's rack tiles by color
void GamePanel::sortRackByColor() {
    std::vector<rummikub::common::Tile> tiles;

    for (int r = 0; r < rackRows; r++) {
        for (auto &c : rackTiles[r]) {
            if (c.has_value()) tiles.push_back(*c);
        }
    }

    // sort normal tiles first, special tiles at the end
    auto compareTiles = [](const rummikub::common::Tile &a, const rummikub::common::Tile &b) {
        if (a.isJoker != b.isJoker) return !a.isJoker;

        if (!a.isJoker) {
            int orderA = colorOrdering(a.color);
            int orderB = colorOrdering(b.color);

            if (orderA != orderB) return orderA < orderB;

            return a.number < b.number;
        }

        bool isABlack = a.id.find("black") != std::string::npos;
        bool isBBlack = b.id.find("black") != std::string::npos;

        // black joker before red joker
        if (isABlack != isBBlack) return isABlack;

        return a.id < b.id;
    };

    std::sort(tiles.begin(), tiles.end(), compareTiles);

    // distribute tiles evenly
    int totalTiles = static_cast<int>(tiles.size());
    int totalRow = totalTiles / rackRows;
    int remTiles = totalTiles % rackRows;

    int maxCols = std::max(1, static_cast<int>(std::floor(gridSize.x / minSlotSize)));

    int currIdx = 0;

    for (int r = 0; r < rackRows; r++) {
        int wantTiles = totalRow + (r < remTiles ? 1 : 0);

        int newCols = std::max(rackMinCols, wantTiles + 1);
        newCols = std::min(newCols, maxCols);

        rackTiles[r].assign(newCols, std::nullopt);

        int limit = std::max(0, newCols - 1);

        for (int c = 0; c < limit && currIdx < totalTiles; c++) {
            rackTiles[r][c] = tiles[currIdx++];
        }

        if (!rackTiles[r].empty()) rackTiles[r].back() = std::nullopt;
    }

    // extra check for any left
    for (int r = 0; r < rackRows && currIdx < totalTiles; r++) {
        int limit = std::max(0, static_cast<int>(rackTiles[r].size()) - 1);
        for (int c = 0; c < limit && currIdx < totalTiles; c++) {
            if (!rackTiles[r][c].has_value()) {
                rackTiles[r][c] = tiles[currIdx++];
            }
        }
    }

    computeRackDimensions();
    computeRackPos();
}

/**
* @brief Converts a tile color to a corresponding shockwave color
* @param c The tile color to convert
* @return The corresponding shockwave color as an sf::Color
*/
static sf::Color tileToShockwaveColor(rummikub::common::TileColor &c) {
    using TC = rummikub::common::TileColor;

    switch (c) {
        case TC::BLACK: return {150, 150, 150, 255};
        case TC::RED:  return {220,  60,  60, 255};
        case TC::BLUE: return { 80, 140, 220, 255};
        case TC::YELLOW: return {240, 210,  90, 255};
        default: return {200, 200, 200, 255};
    }
}

/**
* @brief Creates a shockwave effect at a specified row and column with a given tile color
* @param row The row index where the shockwave originates
* @param col The column index where the shockwave originates
* @param tileColor The color of the tile that triggered the shockwave
*/
void GamePanel::createShockwave(int row, int col, rummikub::common::TileColor tileColor) {
    Shockwave sw;
    sw.originRow = row;
    sw.originCol = col;

    float maxDistRow = std::max(static_cast<float>(row), static_cast<float>(rows - 1 - row));
    float maxDistCol = std::max(static_cast<float>(col), static_cast<float>(cols - 1 - col));
    float maxRadius = std::sqrt(maxDistRow * maxDistRow + maxDistCol * maxDistCol);

    sw.maxRadius = maxRadius - 4.f;

    sw.color = tileToShockwaveColor(tileColor);

    sw.clock.restart();

    shockwaves.push_back(sw);
}

/**
* @brief Handles input events for the game panel
* @param event The SFML event to handle
* @param window The SFML render window
*/
void GamePanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Escape) {
                if (!uiController.getChatOverlay().isOpen()) {
                    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));
                    togglePauseMenu();
                }
            }
        }
    }

    uiController.getChatOverlay().handle_event(event, window);

    if (pauseMenuOpen) {
        resumeButton->handle_event(event, window);
        leaveButton->handle_event(event, window);
        return;
    }

    if (serverPausedGame || rackAnimationActive || uiController.getChatOverlay().isOpen()) return;

    if (event.is<sf::Event::MouseButtonPressed>()) {
        if (const auto* key = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (key->button == sf::Mouse::Button::Left) {
                sf::View view = window.getView();
                sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                sf::Vector2f mousePos = window.mapPixelToCoords(pixelPos, view);

                // check if clicking on a tile in the table
                bool picked = false;

                if (isPlayerTurn()) {
                    for (size_t i = 0; i < tableSets.size() && !picked; i++) {
                        const auto &currTs = tableSets[i];
                        int rowTs = currTs.position / POS_MULT;
                        int colTs = currTs.position % POS_MULT;

                        for (size_t j = 0; j < currTs.tiles.size(); j++) {
                            sf::FloatRect currSlot = slotBounds(rowTs, colTs + static_cast<int>(j));
                            if (currSlot.contains(mousePos)) {
                                // pick up tile, remove from set and move
                                rummikub::common::Tile t = currTs.tiles[j];

                                movingFromTable = true;
                                movingFromRack = false;
                                movingPrevRow = rowTs;
                                movingPrevCol = colTs + static_cast<int>(j);

                                removeTile(static_cast<int>(i), static_cast<int>(j));

                                moving = true;

                                movingTile = t;

                                if (const sf::Texture* texture = tileTexture(uiController, t)) {
                                    float scale = adjustTileScale(texture);
                                    movingSprite.emplace(*texture);
                                    movingSprite->setScale({scale, scale});

                                    sf::FloatRect spriteGb = movingSprite->getGlobalBounds();

                                    movingSprite->setPosition(mousePos - sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f));
                                    movingOffset = mousePos - movingSprite->getPosition();
                                }

                                picked = true;
                                break;
                            }
                        }
                    }
                } else {
                    for (size_t i = 0; i < tableSets.size() && !picked; i++) {
                        const auto &currTs = tableSets[i];
                        int rowTs = currTs.position / POS_MULT;
                        int colTs = currTs.position % POS_MULT;

                        for (size_t j = 0; j < currTs.tiles.size(); j++) {
                            sf::FloatRect currSlot = slotBounds(rowTs, colTs + static_cast<int>(j));

                            if (currSlot.contains(mousePos)) {
                                uiController.setNotificationColor(sf::Color::Red);
                                uiController.displayNotification("Not your turn dumbass");
                                picked = true;
                                break;
                            }
                        }
                    }
                }

                if (!picked) {
                    int currCols = std::max(1, rackCols);

                    sf::Vector2f renderRackSize(static_cast<float>(currCols) * rackSlotWidth, static_cast<float>(rackRows) * rackSlotHeight);
                    sf::FloatRect rackSquare(rackPos, renderRackSize);

                    if (rackSquare.contains(mousePos)) {
                        auto currSlot = getRackSlot(mousePos);
                        int rowT = std::clamp(currSlot.x, 0, rackRows - 1);
                        int colT = currSlot.y;

                        if (colT >= 0 && colT < static_cast<int>(rackTiles[rowT].size()) && rackTiles[rowT][colT].has_value()) {
                            rummikub::common::Tile t = *rackTiles[rowT][colT];

                            removeRackTile(rowT, colT);

                            movingFromTable = false;
                            movingFromRack = true;
                            movingPrevRackRow = rowT;
                            movingPrevRackCol = colT;

                            moving = true;
                            movingTile = t;

                            if (const sf::Texture* texture = tileTexture(uiController, t)) {
                                float scale = adjustRackTileScale(texture);
                                movingSprite.emplace(*texture);
                                movingSprite->setScale({scale, scale});

                                sf::FloatRect spriteGb = movingSprite->getGlobalBounds();

                                movingSprite->setPosition(mousePos - sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f));
                                movingOffset = mousePos - movingSprite->getPosition();
                            }

                            picked = true;
                        }
                    }
                }
            }
        }
        // dragging
    } else if (event.is<sf::Event::MouseMoved>()) {
        if (moving && movingSprite.has_value()) {
            sf::View view = window.getView();
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos = window.mapPixelToCoords(pixelPos, view);

            movingSprite->setPosition(mousePos - movingOffset);
        }
    } else if (event.is<sf::Event::MouseButtonReleased>()) {
        if (const auto* key = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (key->button == sf::Mouse::Button::Left && moving) {

                if (!movingSprite) {
                    moving = false;
                    movingFromTable = false;
                    movingFromRack = false;
                    movingPrevRow = -1;
                    movingPrevCol = -1;
                    movingPrevRackRow = -1;
                    movingPrevRackCol = -1;
                    return;
                }

                // if inside grid, snap to nearest slot
                sf::Vector2f renderGridSize(static_cast<float>(cols) * slotWidth, static_cast<float>(rows) * slotHeight);
                sf::FloatRect gridSquare(gridPos, renderGridSize);

                // same for rack
                int currCols = std::max(1, rackCols);
                sf::Vector2f renderRackSize(static_cast<float>(currCols) * rackSlotWidth, static_cast<float>(rackRows) * rackSlotHeight);
                sf::FloatRect rackSquare(rackPos, renderRackSize);

                sf::FloatRect spriteGb = movingSprite->getGlobalBounds();
                sf::Vector2f spriteCenter = movingSprite->getPosition() + sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f);

                if (gridSquare.contains(spriteCenter)) {
                    if (!isPlayerTurn()) {
                        uiController.setNotificationColor(sf::Color::Red);
                        uiController.displayNotification("Not your turn dumbass");

                        // return tile to origin
                        if (movingFromTable && movingPrevRow >= 0 && movingPrevCol >= 0) {
                            uiController.soundManager.play(uiController.soundManager.getIdFromFilename("impactsound.mp3"));

                            (void)placeTile(movingPrevRow, movingPrevCol, movingTile);
                        } else if (movingFromRack && movingPrevRackRow >= 0 && movingPrevRackCol >= 0) {
                            int currPrevCol = movingPrevRackCol;
                            if (currPrevCol < 0) currPrevCol = static_cast<int>(rackTiles[movingPrevRackRow].size());

                            uiController.soundManager.play(uiController.soundManager.getIdFromFilename("clink.mp3"));

                            placeRackTile(movingPrevRackRow, currPrevCol, movingTile);
                        } else {
                            uiController.soundManager.play(uiController.soundManager.getIdFromFilename("clink.mp3"));

                            placeRackTile(0, static_cast<int>(rackTiles[0].size()), movingTile);
                        }
                    } else {
                        auto nearestSlot = getSlot(spriteCenter);
                        int row = std::clamp(nearestSlot.x, 0, rows - 1);
                        int col = std::max(0, nearestSlot.y);

                        if (!placeTile(row, col, movingTile)) {
                            // return tile to origin
                            if (movingFromTable && movingPrevRow >= 0 && movingPrevCol >= 0) {
                                uiController.soundManager.play(uiController.soundManager.getIdFromFilename("impactsound.mp3"));

                                (void)placeTile(movingPrevRow, movingPrevCol, movingTile);
                            } else if (movingFromRack && movingPrevRackRow >= 0 && movingPrevRackCol >= 0) {
                                int currPrevCol = movingPrevRackCol;
                                if (currPrevCol < 0) currPrevCol = static_cast<int>(rackTiles[movingPrevRackRow].size());

                                uiController.soundManager.play(uiController.soundManager.getIdFromFilename("clink.mp3"));

                                placeRackTile(movingPrevRackRow, currPrevCol, movingTile);
                            } else {
                                uiController.soundManager.play(uiController.soundManager.getIdFromFilename("clink.mp3"));

                                placeRackTile(0, static_cast<int>(rackTiles[0].size()), movingTile);
                            }
                        } else {
                            uiController.soundManager.play(uiController.soundManager.getIdFromFilename("impactsound.mp3"));
                        }
                    }

                } else if (rackSquare.contains(spriteCenter)) {
                    auto nearestSlot = getRackSlot(spriteCenter);
                    int row = std::clamp(nearestSlot.x, 0, rackRows - 1);
                    int col = std::max(0, nearestSlot.y);

                    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("clink.mp3"));

                    placeRackTile(row, col, movingTile);
                } else {
                    // return tile to origin
                    if (movingFromTable && movingPrevRow >= 0 && movingPrevCol >= 0) {
                        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("impactsound.mp3"));

                        (void)placeTile(movingPrevRow, movingPrevCol, movingTile);
                    } else if (movingFromRack && movingPrevRackRow >= 0 && movingPrevRackCol >= 0) {
                        int currPrevCol = movingPrevRackCol;
                        if (currPrevCol < 0) currPrevCol = static_cast<int>(rackTiles[movingPrevRackRow].size());

                        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("clink.mp3"));

                        placeRackTile(movingPrevRackRow, currPrevCol, movingTile);
                    } else {
                        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("clink.mp3"));

                        placeRackTile(0, static_cast<int>(rackTiles[0].size()), movingTile);
                    }
                }

                moving = false;
                movingSprite.reset();

                movingFromTable = false;
                movingFromRack = false;
                movingPrevRow = -1;
                movingPrevCol = -1;
                movingPrevRackRow = -1;
                movingPrevRackCol = -1;
            }
        }
    }

    //returnButton->handle_event(event, window);
    sortNumberButton->handle_event(event, window);
    sortColorButton->handle_event(event, window);
    endTurnButton->handle_event(event, window);
    resetTableButton->handle_event(event, window);
    chatButton->handle_event(event, window);
}