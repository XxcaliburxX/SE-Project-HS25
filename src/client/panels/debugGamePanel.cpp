#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <random>
#include <sstream>

#include "client/panels/debugGamePanel.h"

#include "client/clientApp.h"
#include "client/panels/button.h"
#include "client/soundmanager.h"
#include "client/uiController.h"
#include "client/networkClient.h"
#include <nlohmann/json.hpp>

/**
* @file debugGamePanel.cpp
* @brief Implementation of DebugGamePanel for testing tile movement and grid system
*/

static constexpr int POS_MULT = 100000; // pos encoding
static constexpr float ROW_DIST = 8.f;  // vertical padding multiplier
static constexpr int BASE_COLS = 16;    // base table columns
static constexpr int BASE_ROWS = 6;     // base table rows
static constexpr std::size_t MAX_AVATARS = 5;

/**
* @brief Construct a new Debug Game Panel:: Debug Game Panel object
* @param ui Reference to the UI controller
*/
DebugGamePanel::DebugGamePanel(UiController& ui): Panel(ui) {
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

    endTurnButton = std::make_unique<Button>(1753, 610, 0, 0, sf::Vector2f(0.20,0.20),
        "checkmark.png", "ui-click.mp3", "", [&]() {
            this->onEndTurn();
        }, uiController);

    resetTableButton = std::make_unique<Button>(1753, 400, 0, 0, sf::Vector2f(0.20,0.20),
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
            chatOpen = !chatOpen;
            chatInputActive = chatOpen;

            if (chatOpen) chatHasUnread = false;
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

    // TODO: hardcode avatars for now, implement after lobby panel is done
    avatars = {
        {1, "Flipi03", 7},
        //{2, "Rici666615", 12},
        //{3, "Jeff", 99},
        //{4, "Player4", 14},
        //{5, "Player5", 11},
    };

    chatOpen = false;
    chatInputActive = false;
    chatHasUnread = false;
    chatInputText.clear();
    chatMessages.clear();
    maxChatMessages = 128;
}

/// @brief Destructor for DebugGamePanel
DebugGamePanel::~DebugGamePanel() = default;

/// @brief Called when entering the game panel
void DebugGamePanel::on_enter() {
    std::cout << "Entering Game" << std::endl;
    uiController.soundManager.stopAllMusic();
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));

    lowTimerMusicId = uiController.soundManager.getIdFromFilename("lowTimer.mp3");
    animationSoundId = uiController.soundManager.getIdFromFilename("clink.mp3");

    // create playlist
    gameMusicPlaylist.clear();

    int baseId = uiController.soundManager.getIdFromFilename("gameMusic.mp3");
    if (baseId >= 0) gameMusicPlaylist.push_back(baseId);

    for (int i = 2; i <= 10; i++) {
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

    rackTiles.assign(rackRows, std::vector<std::optional<rummikub::common::Tile>>(rackMinCols, std::nullopt));

    std::vector<rummikub::common::Tile> tilePool = buildTilePool();

    dealInitialTiles(tilePool, 14);

    computeDimensions();

    timerRemaining = 70.f;
    timerClock.restart();
    timerRunning = true;
    sentTimerEnded = false;

    startRackAnimation();
}

/// @brief Called when exiting the game panel
void DebugGamePanel::on_exit() {
    std::cout << "Exiting GamePanel" << std::endl;
}

/**
* @brief Generate a unique key for a rack slot based on its row and column
* @param row The row of the rack slot
* @param col The column of the rack slot
* @return An integer key representing the rack slot
*/
static int rackKey(int row, int col) {
    return (row << 16) ^ col;
}

/// @brief Play the current game music from the playlist
void DebugGamePanel::playCurrentGameMusic() {
    if (gameMusicPlaylist.empty()) return;

    gameMusicId = gameMusicPlaylist[currentGameMusicIndex];

    uiController.soundManager.playMusic(gameMusicId, false);

    if (uiController.soundManager.getGlobalMusicOn()) {
        if (lowTimerActive) {
            uiController.soundManager.setMusicVolume(gameMusicId, std::min(10.f, uiController.soundManager.settingsVolume));
        } else {
            uiController.soundManager.setMusicVolume(gameMusicId, uiController.soundManager.settingsVolume);
        }
    }
}

/// @brief Update the game panel state
void DebugGamePanel::tick() {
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

    // update playlist
    if (!gameMusicPlaylist.empty() && uiController.soundManager.isMusic(gameMusicId)) {
        if (uiController.soundManager.getMusicStatus(gameMusicId) == sf::Music::Status::Stopped) {
            currentGameMusicIndex = (currentGameMusicIndex + 1) % gameMusicPlaylist.size();
            playCurrentGameMusic();
        }
    }

    // update timer
    float timeSeconds;

    if (serverPausedGame) {
        timerClock.restart();
        timeSeconds = 0.f;
    } else {
        timeSeconds = timerClock.restart().asSeconds();
    }

    if (timerRunning && timerRemaining > 0.f) {
        timerRemaining = std::max(0.f, timerRemaining - timeSeconds);
        if (timerRemaining <= 0.f) {
            timerRunning = false;

            if (!sentTimerEnded) {
                onTimerEnded();
                sentTimerEnded = true;
            }
        }
    }

    // start low timer behaviour
    if (!lowTimerActive && timerRemaining > 0.f && timerRemaining <= 20.f) {
        lowTimerActive = true;
        blinkTimer = 0.f;
        blinkOn = true;

        if (lowTimerMusicId >= 0) {
            uiController.soundManager.play(lowTimerMusicId);
            uiController.soundManager.setMusicVolume(lowTimerMusicId, uiController.soundManager.settingsVolume);
        }

        if (uiController.soundManager.settingsVolume >= 10.f && uiController.soundManager.getGlobalMusicOn()) {
            uiController.soundManager.setMusicVolume(gameMusicId, 10.f);
        }
    }

    // update blink behaviour and end low timer
    if (lowTimerActive) {
        blinkTimer += timeSeconds;

        if (blinkTimer >= 0.33f) {
            blinkOn = !blinkOn;
            blinkTimer = 0.f;
        }

        if (timerRemaining <= 0.f) {
            lowTimerActive = false;
            blinkOn = false;
            blinkTimer = 0.f;

            if (lowTimerMusicId >= 0) {
                uiController.soundManager.stopMusic(lowTimerMusicId);
            }

            if (uiController.soundManager.getGlobalMusicOn()) {
                uiController.soundManager.setMusicVolume(gameMusicId, uiController.soundManager.settingsVolume);
            }
        }
    }

    computeDimensions();

    if (rackAnimationActive) {
        if (!serverPausedGame) {
            rackAnimationElapsed += timeSeconds;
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

    chatTimeCursor += 1.f / 60.f;
    if (chatTimeCursor > 0.5f) {
        chatShowCursor = !chatShowCursor;
        chatTimeCursor = 0.f;
    }
}

/// @brief Check if it's the local player's turn
bool DebugGamePanel::isPlayerTurn() {
    return uiController.getClientApp()->getLocalId() == currentPlayerIdTurn;
}

/**
* @brief Set the server paused state of the game
* @param paused True if the server has paused the game, false otherwise
*/
void DebugGamePanel::setServerPausedGame(bool paused) {
    if (paused == serverPausedGame) return;

    serverPausedGame = paused;

    timerClock.restart();
}

/// @brief Toggle the pause menu open or closed
void DebugGamePanel::togglePauseMenu() {
    pauseMenuOpen = !pauseMenuOpen;
}

/// @brief Handle the action of leaving the pause menu
void DebugGamePanel::handlePauseMenuLeave() {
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

        uiController.switchToPanel("lobbylist");
    } else {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not connected to server");

        uiController.switchToPanel("title");
    }

    pauseMenuOpen = false;
}

/**
* @brief Check if a rack animation is active for a specific slot
* @param row The row of the rack slot
* @param col The column of the rack slot
* @return True if the rack animation is active for the specified slot, false otherwise
*/
bool DebugGamePanel::rackAnimationHasSlot(int row, int col) const {
    return rackAnimationStartTime.find(rackKey(row, col)) != rackAnimationStartTime.end();
}

/// @brief Start the rack animation for occupied slots
void DebugGamePanel::startRackAnimation() {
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
* @brief Calculate the rack animation scale for a specific slot
* @param row The row of the rack slot
* @param col The column of the rack slot
* @param out Output parameter to receive the calculated scale
* @return The calculated scale for the rack animation
*/
float DebugGamePanel::rackAnimationScale(int row, int col, float& out) const {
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

/**
* @brief Send a chat message to the server
* @param text The chat message text to send
*/
void DebugGamePanel::sendChatMessage(const std::string& text) {
    if (text.empty()) return;

    appendChatMessage("You", text, true);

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
    msg.type = rummikub::common::MessageType::SENDCHATMESSAGE;
    msg.payload = nlohmann::json::object();
    msg.payload["text"] = text;

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            //uiController.setNotificationColor(sf::Color::Green);
            //uiController.displayNotification("Sent chat message");
            appendChatMessage("You", text, true);
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to send chat message");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/**
* @brief Append a chat message to the chat history
* @param sender The sender of the chat message
* @param text The chat message text
* @param self Indicates if the message is from the local player
*/
void DebugGamePanel::appendChatMessage(const std::string& sender, const std::string& text, bool self) {
    if (text.empty()) return;

    ChatMessage cm;
    cm.sender = sender;
    cm.text = text;
    cm.self = self;
    cm.timestamp = std::chrono::system_clock::now();

    chatMessages.push_back(std::move(cm));

    if (chatMessages.size() > maxChatMessages) {
        chatMessages.pop_front();
    }

    if (!chatOpen && !self) {
        chatHasUnread = true;
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));

        uiController.setNotificationColor(sf::Color::Magenta);
        uiController.displayNotification("You have new messages");
    } else {
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));
    }
}



////////////////////////////////////////////////////////////////////////////////
/// @brief Handle the end turn action
void DebugGamePanel::onEndTurn() {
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

    nlohmann::json tableArray = nlohmann::json::array();

    for (const auto& ts : tableSets) {
        nlohmann::json currTs;
        currTs["id"] = ts.id;
        currTs["position"] = ts.position;
        currTs["tiles"] = nlohmann::json::array();

        for (const auto& t : ts.tiles) {
            currTs["tiles"].push_back(t);
        }

        tableArray.push_back(currTs);
    }

    msg.payload["table"] = tableArray;

    nlohmann::json rackArray = nlohmann::json::array();

    for (const auto& r : rackTiles) {
        nlohmann::json currRow = nlohmann::json::array();

        for (const auto& t : r) {
            if (t.has_value()) {
                currRow.push_back(*t);
            } else {
                currRow.push_back(nullptr);
            }
        }

        rackArray.push_back(currRow);
    }

    msg.payload["rack"] = rackArray;

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            uiController.setNotificationColor(sf::Color::Green);
            uiController.displayNotification("Ending turn...");
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to end turn");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/// @brief Handle the reset table action
void DebugGamePanel::onResetTable() {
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

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            uiController.setNotificationColor(sf::Color::Green);
            uiController.displayNotification("Resetting table...");
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to reset table");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/// @brief Handle the timer ended action
void DebugGamePanel::onTimerEnded() {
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

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            uiController.setNotificationColor(sf::Color::Yellow);
            uiController.displayNotification("Timer ended!");
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to send end of timer");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/// @brief Send the current table state to the server
void DebugGamePanel::sendTableState() {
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
    msg.type = rummikub::common::MessageType::SENDTABLESTATE;
    msg.payload = nlohmann::json::object();

    nlohmann::json tableArray = nlohmann::json::array();

    for (const auto& ts : tableSets) {
        nlohmann::json currTs;
        currTs["id"] = ts.id;
        currTs["position"] = ts.position;
        currTs["tiles"] = nlohmann::json::array();

        for (const auto& t : ts.tiles) {
            currTs["tiles"].push_back(t);
        }

        tableArray.push_back(currTs);
    }

    msg.payload["table"] = tableArray;

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            //uiController.setNotificationColor(sf::Color::Yellow);
            //uiController.displayNotification("Sent table state");
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to send table state");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

// TODO: change this after server side game class
/* build tile pool locally for now, might need to be shifted to
 * server and only keep mapping (id -> tile/texture) client side
 //from ian: copied this code to server/game.cpp.
 */
/// @brief Build the initial tile pool for the game 
std::vector<rummikub::common::Tile> DebugGamePanel::buildTilePool() {
    std::vector<rummikub::common::Tile> tilePool;
    tilePool.reserve(106);

    using TC = rummikub::common::TileColor;

    auto addTwo = [&](TC color, int number) {
        for (int i = 0; i < 2; i++) {
            rummikub::common::Tile t;
            std::ostringstream os;

            char prefix = 'b';

            switch (color) {
            case TC::BLACK: prefix = 'b'; break;
            case TC::BLUE: prefix = 'u'; break; // u for blue
            case TC::RED: prefix = 'r'; break;
            case TC::YELLOW: prefix = 'y'; break;
            default: prefix = 'x'; break;
            }

            os << prefix << "_" << number << "_" << i;
            t.id = os.str();
            t.number = number;
            t.color = color;
            t.isRack = false;
            t.isJoker = false;
            t.value = number;
            tilePool.push_back(std::move(t));
        }
    };

    // fill pool with normal tiles
    for (int i = 1; i <= 13; i++) {
        addTwo(TC::BLACK, i);
        addTwo(TC::BLUE, i);
        addTwo(TC::RED, i);
        addTwo(TC::YELLOW, i);
    }

    rummikub::common::Tile jokerBlack;
    jokerBlack.id = "joker_black";
    jokerBlack.number = 0;
    jokerBlack.color = TC::BLACK;
    jokerBlack.isRack = false;
    jokerBlack.isJoker = true;
    jokerBlack.value = 30;
    tilePool.push_back(std::move(jokerBlack));

    rummikub::common::Tile jokerRed;
    jokerRed.id = "joker_red";
    jokerRed.number = 0;
    jokerRed.color = TC::RED;
    jokerRed.isRack = false;
    jokerRed.isJoker = true;
    jokerRed.value = 30;
    tilePool.push_back(std::move(jokerRed));

    return tilePool;
}

/**
* @brief Get the texture for a specific tile
* @param ui Reference to the UI controller
* @param t The tile for which to get the texture
* @return Pointer to the texture of the specified tile
*/
const sf::Texture* DebugGamePanel::tileTexture(const UiController& ui, const rummikub::common::Tile& t) {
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

/**
* @brief Deal initial tiles to the player's rack
* @param tilePool The pool of tiles to draw from
* @param n The number of tiles to deal
*/
void DebugGamePanel::dealInitialTiles(std::vector<rummikub::common::Tile>& tilePool, int n) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::shuffle(tilePool.begin(), tilePool.end(), gen);

    for (int r = 0; r < rackRows; r++) {
        if (static_cast<int>(rackTiles[r].size()) < rackMinCols) {
            rackTiles[r].resize(rackMinCols, std::nullopt);
        }
    }

    int perRow = (n + rackRows - 1) / rackRows;
    int tilesPlaced = 0;

    for (int r = 0; r < rackRows && tilesPlaced < n; r++) {
        for (int c = 0; c < perRow && tilesPlaced < n; c++) {
            if (tilePool.empty()) break;

            rummikub::common::Tile t = tilePool.back();
            tilePool.pop_back();

            t.isRack = true;

            placeRackTile(r, c, t);
            tilesPlaced++;
        }
    }
}

/// @brief Compute the dimensions of the game grid and tiles
void DebugGamePanel::computeDimensions() {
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

/// @brief Compute the dimensions of the player's rack and tiles
void DebugGamePanel::computeRackDimensions() {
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

/// @brief Compute the position of the player's rack
void DebugGamePanel::computeRackPos() {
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
* @brief Get the grid slot at a specific position
* @param p The position to check
* @return The row and column of the grid slot at the specified position
*/
sf::Vector2i DebugGamePanel::getSlot(const sf::Vector2f& p) const {
    sf::Vector2f localPos = p - gridPos;

    int col = static_cast<int>(std::floor(localPos.x / slotWidth));
    int row = static_cast<int>(std::floor(localPos.y / slotHeight));

    return {row, col};
}

/**
* @brief Get the bounds of a specific grid slot
* @param row The row of the grid slot
* @param col The column of the grid slot
* @return The bounds of the specified grid slot
*/
sf::FloatRect DebugGamePanel::slotBounds(int row, int col) const {
    return {{gridPos.x + static_cast<float>(col) * slotWidth, gridPos.y + static_cast<float>(row) * slotHeight}, {slotWidth, slotHeight}};
}

/**
* @brief Get the rack slot at a specific position
* @param p The position to check
* @return The row and column of the rack slot at the specified position
*/
sf::Vector2i DebugGamePanel::getRackSlot(const sf::Vector2f& p) const {
    sf::Vector2f localPos = p - rackPos;

    int col = static_cast<int>(std::floor(localPos.x / rackSlotWidth));
    int row = static_cast<int>(std::floor(localPos.y / rackSlotHeight));

    return {row, col};
}

/**
* @brief Get the bounds of a specific rack slot
* @param row The row of the rack slot
* @param col The column of the rack slot
* @return The bounds of the specified rack slot
*/
sf::FloatRect DebugGamePanel::rackSlotBounds(int row, int col) const {
    return {{rackPos.x + static_cast<float>(col) * rackSlotWidth, rackPos.y + static_cast<float>(row) * rackSlotHeight}, {rackSlotWidth, rackSlotHeight}};
}

/**
* @brief Adjust the tile scale for a specific texture
* @param texture Pointer to the texture of the tile
* @return The adjusted tile scale
*/
float DebugGamePanel::adjustTileScale(const sf::Texture* texture) const {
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
* @brief Adjust the rack tile scale for a specific texture
* @param texture Pointer to the texture of the rack tile
* @return The adjusted rack tile scale
*/
float DebugGamePanel::adjustRackTileScale(const sf::Texture* texture) const {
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
* @brief Draw the background of the game panel
* @param window Reference to the render window
*/
void DebugGamePanel::drawBackground(sf::RenderWindow& window) {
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
* @brief Draw the grid of the game panel
* @param window Reference to the render window
*/
void DebugGamePanel::drawGrid(sf::RenderWindow& window) {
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
* @brief Draw shockwave effects on the grid
* @param window Reference to the render window
*/
void DebugGamePanel::drawShockwave(sf::RenderWindow& window) {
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
* @brief Draw the tiles on the game table
* @param window Reference to the render window
*/
void DebugGamePanel::drawTable(sf::RenderWindow& window) {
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
        }
    }
}

// draw rack background, slots and tiles
/**
* @brief Draw the player's rack
* @param window Reference to the render window
*/
void DebugGamePanel::drawRack(sf::RenderWindow& window) {
    int currCols = std::max(1, rackCols);

    sf::Vector2f renderRackSize(static_cast<float>(currCols) * rackSlotWidth, static_cast<float>(rackRows) * rackSlotHeight);

    /*sf::RectangleShape bgRack({renderRackSize});
    bgRack.setPosition(rackPos);
    bgRack.setFillColor(sf::Color(255, 255, 255, 10));
    bgRack.setOutlineColor(sf::Color(255, 255, 255, 50));
    bgRack.setOutlineThickness(5.f);
    window.draw(bgRack);*/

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
        }
    }
}

/**
* @brief Draw highlight effects when moving a tile
* @param window Reference to the render window
*/
void DebugGamePanel::drawHighlight(sf::RenderWindow& window) {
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
* @brief Draw the turn indicator
* @param window Reference to the render window
*/
void DebugGamePanel::drawTurnIndicator(sf::RenderWindow& window) {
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
    txt.setFillColor(sf::Color::Black);
    txt.setOutlineColor(sf::Color::White);
    txt.setOutlineThickness(5.f);
    window.draw(txt);
}

/**
* @brief Draw the timer indicator
* @param window Reference to the render window
*/
void DebugGamePanel::drawTimerIndicator(sf::RenderWindow& window) {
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

/**
* @brief Draw the avatars of the players
* @param window Reference to the render window
*/
void DebugGamePanel::drawAvatars(sf::RenderWindow& window) {
    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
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

    const sf::Texture* refTexture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("avatar2.png"));
    if (!refTexture) return;

    float avatarHalfHeight = (static_cast<float>(refTexture->getSize().y) * avatarScale) * 0.5f;

    const float containerTop = topY - 135.f - (static_cast<float>(refTexture->getSize().y) * baseAvatarScale * 0.5f);
    const float containerBottom = bottomY + 45.f + (static_cast<float>(refTexture->getSize().y) * baseAvatarScale * 0.5f);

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
        nameTxt.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
                           textBounds.position.y + textBounds.size.y / 2.f});
        nameTxt.setPosition({x, y - usernameOffset});
        nameTxt.setFillColor(sf::Color::Black);

        const bool isTurn = (currAvatar.id == currentPlayerIdTurn);
        nameTxt.setOutlineColor(isTurn ? sf::Color::Green : sf::Color::White);
        nameTxt.setOutlineThickness(outlineThickness);
        window.draw(nameTxt);

        // draw rack count
        sf::Text rackTxt(*font);
        rackTxt.setString(std::to_string(currAvatar.rackCount));
        rackTxt.setCharacterSize(rackCountSize);

        sf::FloatRect rackTextBounds = rackTxt.getLocalBounds();
        rackTxt.setOrigin({rackTextBounds.position.x + rackTextBounds.size.x / 2.f,
                           rackTextBounds.position.y + rackTextBounds.size.y / 2.f});
        rackTxt.setPosition({x, y + rackCountOffset});
        rackTxt.setFillColor(sf::Color::Black);
        rackTxt.setOutlineColor(sf::Color::White);
        rackTxt.setOutlineThickness(outlineThickness);
        window.draw(rackTxt);
    }
}

/**
* @brief Draw the server paused game overlay
* @param window Reference to the render window
*/
void DebugGamePanel::drawServerPausedGame(sf::RenderWindow& window) {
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
}

/**
* @brief Draw the pause menu overlay
* @param window Reference to the render window
*/
void DebugGamePanel::drawPauseMenu(sf::RenderWindow& window) {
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
* @brief Draw the chat overlay
* @param window Reference to the render window
*/
void DebugGamePanel::drawChat(sf::RenderWindow& window) {
    if (!chatOpen && !chatHasUnread) {
        return;
    }

    sf::RectangleShape darken(sf::Vector2f(1920.f, 1080.f));
    darken.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(darken);

    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) return;

    sf::FloatRect bgRec;

    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("settingsWindow.png"))) {
        sf::Sprite sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        sprite.setOrigin({textureX / 2, textureY / 2});

        sprite.setPosition(sf::Vector2f(static_cast<float>(960), static_cast<float>(540)));

        float scale = 0.8f;

        sprite.setScale({scale, scale});

        window.draw(sprite);

        sf::Vector2f bgSize(textureX * scale, textureY * scale);

        bgRec = sf::FloatRect(sprite.getPosition() - sf::Vector2f(bgSize.x / 2, bgSize.y / 2), bgSize);
    }

    const sf::Color darkBrown(74, 36, 22);
    const sf::Color goldNormal(254, 189, 59);
    const sf::Color goldFocused(255, 209, 63);
    const sf::Color creamNormal(254, 233, 198);
    const sf::Color creamFocused(255, 255, 219);

    sf::Text title(*font);
    title.setString("CHAT");
    title.setCharacterSize(60);
    title.setFillColor(darkBrown);
    title.setOutlineColor(sf::Color::White);
    title.setOutlineThickness(4.f);

    sf::FloatRect textBounds = title.getLocalBounds();
    float titleX = bgRec.position.x + bgRec.size.x / 2.f - (textBounds.position.x + textBounds.size.x / 2.f);
    float titleY = bgRec.position.y + 110.f;
    title.setPosition({titleX, titleY});
    window.draw(title);

    if (!chatOpen) return;

    const float fieldHeight = 50.f;
    const float fieldMarginX = 60.f;
    const float fieldMarginBottom = 40.f;

    sf::FloatRect inputFieldSquare({bgRec.position.x + fieldMarginX + 60.f,
        bgRec.position.y + bgRec.size.y - fieldMarginBottom - fieldHeight - 80.f},
        {bgRec.size.x - 2.f * fieldMarginX - 120.f, fieldHeight});

    const float chatTop    = bgRec.position.y + 190.f;
    const float chatBottom = inputFieldSquare.position.y - 10.f;
    const float lineHeight = 37.f;

    auto maxLines = static_cast<std::size_t>((chatBottom - chatTop) / lineHeight);

    // chat history wrapper
    auto wrapText = [&](const std::string& s, float maxWidth, const sf::Font& f, unsigned int charSize) {
        std::vector<std::string> lines;

        if (s.empty()) {
            lines.emplace_back("");
            return lines;
        }

        sf::Text measure(f, "", charSize);

        std::istringstream iss(s);
        std::string word;
        std::string current;

        while (iss >> word) {
            std::string candidate = current.empty() ? word : current + " " + word;
            measure.setString(candidate);
            float width = measure.getLocalBounds().size.x;

            if (width <= maxWidth) {
                current = candidate;
            } else {
                if (!current.empty()) {
                    lines.push_back(current);
                    current.clear();
                }

                // if word too long, split it
                measure.setString(word);
                if (measure.getLocalBounds().size.x <= maxWidth) {
                    current = word;
                } else {
                    std::string chunk;
                    for (char c : word) {
                        std::string currChunk = chunk + c;
                        measure.setString(currChunk);

                        if (measure.getLocalBounds().size.x <= maxWidth) {
                            chunk = currChunk;
                        } else {
                            if (!chunk.empty()) {
                                lines.push_back(chunk);
                            }
                            chunk = std::string(1, c);
                        }
                    }
                    if (!chunk.empty()) {
                        current = chunk;
                    }
                }
            }
        }

        if (!current.empty()) {
        lines.push_back(current);
        }

        return lines;
    };

    struct VisualLine {
        std::string text;
        bool self;
    };

    std::vector<VisualLine> visualLines;

    float chatTextX      = bgRec.position.x + 130.f;
    float chatTextMaxX   = bgRec.position.x + bgRec.size.x - 120.f;
    float chatTextWidth = chatTextMaxX - chatTextX;

    for (const ChatMessage& cm : chatMessages) {
        std::string fullLine = cm.sender.empty()
            ? cm.text
            : (cm.sender + ": " + cm.text);

        auto wrapped = wrapText(fullLine, chatTextWidth, *font, 35);

        for (const std::string& l : wrapped) {
            visualLines.push_back({l, cm.self});
        }
    }

    std::size_t totalLines = visualLines.size();
    std::size_t startIndex = (totalLines > maxLines) ? (totalLines - maxLines) : 0;

    float lineY = chatTop;

    for (std::size_t i = startIndex; i < totalLines; i++) {
        const auto& currLine = visualLines[i];

        sf::Text chatTxt(*font);
        chatTxt.setString(currLine.text);
        chatTxt.setCharacterSize(35);
        chatTxt.setPosition({chatTextX, lineY});

        if (currLine.self) {
            chatTxt.setFillColor(sf::Color::Cyan);
        } else {
            chatTxt.setFillColor(sf::Color::White);
        }

        chatTxt.setOutlineColor(sf::Color::Black);
        chatTxt.setOutlineThickness(2.f);
        window.draw(chatTxt);

        lineY += lineHeight;
        if (lineY > chatBottom) break;
    }



    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float px = position.x;
        float py = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;

        // corners
        sf::CircleShape tl(radius); tl.setFillColor(fillColor); tl.setPosition(sf::Vector2f(px, py)); window.draw(tl);
        sf::CircleShape tr(radius); tr.setFillColor(fillColor); tr.setPosition(sf::Vector2f(px + w - 2 * radius, py)); window.draw(tr);
        sf::CircleShape bl(radius); bl.setFillColor(fillColor); bl.setPosition(sf::Vector2f(px, py + h - 2 * radius)); window.draw(bl);
        sf::CircleShape br(radius); br.setFillColor(fillColor); br.setPosition(sf::Vector2f(px + w - 2 * radius, py + h - 2 * radius)); window.draw(br);

        // sides
        sf::RectangleShape topRect(sf::Vector2f(w - 2 * radius, 2 * radius));    topRect.setFillColor(fillColor); topRect.setPosition(sf::Vector2f(px + radius, py)); window.draw(topRect);
        sf::RectangleShape bottomRect(sf::Vector2f(w - 2 * radius, 2 * radius)); bottomRect.setFillColor(fillColor); bottomRect.setPosition(sf::Vector2f(px + radius, py + h - 2 * radius)); window.draw(bottomRect);
        sf::RectangleShape leftRect(sf::Vector2f(2 * radius, h - 2 * radius));   leftRect.setFillColor(fillColor); leftRect.setPosition(sf::Vector2f(px, py + radius)); window.draw(leftRect);
        sf::RectangleShape rightRect(sf::Vector2f(2 * radius, h - 2 * radius));  rightRect.setFillColor(fillColor); rightRect.setPosition(sf::Vector2f(px + w - 2 * radius, py + radius)); window.draw(rightRect);
    };

    auto drawChatField = [&](const sf::FloatRect& rec, const std::string& value, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size     = rec.size;
        float px = position.x;
        float py = position.y;
        float w = size.x;
        float h = size.y;

        float padding = 6.f;

        roundedRectangle(sf::FloatRect({px, py}, {w, h}), darkBrown, focused);

        roundedRectangle(sf::FloatRect({px + padding, py + padding},
            {w - 2 * padding, h - 2 * padding}), focused ? goldFocused : goldNormal, focused);

        roundedRectangle(sf::FloatRect({px + 2 * padding, py + 2 * padding},
            {w - 4 * padding, h - 4 * padding}), focused ? creamFocused : creamNormal, focused);

        std::string base = value;
        if (focused && chatShowCursor) {
            base.push_back('|');
        }

        sf::Text txt(*font);
        txt.setCharacterSize(24);

        if (base.empty() && !focused) {
            txt.setString("Type a message...");
            txt.setFillColor(sf::Color(130, 130, 130));
            txt.setPosition(sf::Vector2f(px + 24.f, py + 8.f));
            window.draw(txt);
            return;
        }

        float inputLeft  = px + 24.f;
        float inputRight = px + w - 24.f;
        float inputWidth      = inputRight - inputLeft;

        std::string visible = base;
        txt.setString(visible);
        float fullWidth = txt.getLocalBounds().size.x;

        if (fullWidth > inputWidth) {
            std::string best;
            bool found = false;

            for (std::size_t i = 0; i < visible.size(); i++) {
                std::string candidate = visible.substr(i);
                txt.setString(candidate);
                float width = txt.getLocalBounds().size.x;

                if (width <= inputWidth) {
                    best = candidate;
                    found = true;
                    break;
                }
            }

            if (found) {
                visible = best;
            } else if (!visible.empty()) {
                visible = visible.substr(visible.size() - 1);
            }
        }

        txt.setString(visible);
        txt.setFillColor(sf::Color::Black);
        txt.setPosition(sf::Vector2f(inputLeft, py + 8.f));
        window.draw(txt);
    };

    drawChatField(inputFieldSquare, chatInputText, chatInputActive);
}

/**
* @brief Draw the chat notification icon
* @param window Reference to the render window
*/
void DebugGamePanel::drawNotification(sf::RenderWindow& window) {
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("notiCircle.png"))) {
        sf::Sprite sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        sprite.setOrigin({textureX / 2, textureY / 2});

        sprite.setPosition(sf::Vector2f(static_cast<float>(250), static_cast<float>(895)));

        float scale = 0.08f;

        sprite.setScale({scale, scale});

        window.draw(sprite);
    }
}




// MAIN DRAW FUNCTION
/**
* @brief Main draw function for the game panel
* @param window Reference to the render window
*/
void DebugGamePanel::draw(sf::RenderWindow& window) {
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

    drawHighlight(window);

    drawTable(window);

    drawRack(window);

    drawTurnIndicator(window);

    drawTimerIndicator(window);

    drawAvatars(window);

    if (chatHasUnread) {
        drawNotification(window);
    }

    drawChat(window);

    // draw moving tile
    if (moving && movingSprite.has_value()) {
        window.draw(*movingSprite);
    }

    if (serverPausedGame) {
        drawServerPausedGame(window);
    }

    if (pauseMenuOpen) {
        drawPauseMenu(window);
    }
}

/**
* @brief Build the row tile sets for a given row
* @param row The row index
* @return A vector of RowTs representing the tile sets in the row
*/
std::vector<DebugGamePanel::RowTs> DebugGamePanel::buildRowTs(int row) const {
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
* @brief Rebuild the table sets for a given row from the provided row tile sets
* @param row The row index
* @param rowSets The vector of RowTs representing the tile sets in the row
*/
void DebugGamePanel::rebuildTable(int row, const std::vector<RowTs>& rowSets) {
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
* @brief Sort the table sets based on their position
* @param sets Reference to the vector of TableSet objects to be sorted
*/
static void sortTableSets(std::vector<rummikub::common::TableSet> &sets) {
    std::sort(sets.begin(), sets.end(), [](const rummikub::common::TableSet &a, const rummikub::common::TableSet &b) {
        return a.position < b.position;
    });
}

/**
* @brief Find the tile set that contains the specified column
* @param rowSets The vector of RowTs representing the tile sets in the row
* @param col The column index to search for
* @return The index of the tile set containing the column, or -1 if not found
*/
int DebugGamePanel::findTileSet(const std::vector<RowTs>& rowSets, int col) const {
    for (size_t i = 0; i < rowSets.size(); i++) {
        int s = rowSets[i].startCol;
        int e = s + static_cast<int>(rowSets[i].tiles.size()) - 1;

        if (col >= s && col <= e) return static_cast<int>(i);
    }

    return -1;
}

/**
* @brief Find the tile set immediately to the left of the specified column
* @param rowSets The vector of RowTs representing the tile sets in the row
* @param col The column index to search for
* @return The index of the left tile set, or -1 if not found
*/
int DebugGamePanel::findLeftSet(const std::vector<RowTs>& rowSets, int col) const {
    for (int i = static_cast<int>(rowSets.size()) - 1; i >= 0; i--) {
        int s = rowSets[i].startCol;
        int e = s + static_cast<int>(rowSets[i].tiles.size()) - 1;

        if (e == col - 1) return i;
        if (e < col - 1) break;
    }

    return -1;
}

/**
* @brief Find the tile set immediately to the right of the specified column
* @param rowSets The vector of RowTs representing the tile sets in the row
* @param col The column index to search for
* @return The index of the right tile set, or -1 if not found
*/
int DebugGamePanel::findRightSet(const std::vector<RowTs>& rowSets, int col) const {
    for (int i = 0; i < rowSets.size(); i++) {
        int s = rowSets[i].startCol;

        if (s == col + 1) return i;
        if (s > col + 1) break;
    }

    return -1;
}

/**
* @brief Adjust the starting columns of the tile sets to ensure proper spacing
* @param rowSets Reference to the vector of RowTs representing the tile sets in the row
*/
void DebugGamePanel::adjustRowTs(std::vector<RowTs>& rowSets) const {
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
* @brief Get the maximum column index occupied by the tile sets in the row
* @param rowSets The vector of RowTs representing the tile sets in the row
* @return The maximum column index
*/
int DebugGamePanel::getRowMaxCol(const std::vector<RowTs>& rowSets) const {
    int maxCol = -1;

    for (const auto &ts : rowSets) {
        if (ts.tiles.empty()) continue;
        int endCol = ts.startCol + static_cast<int>(ts.tiles.size()) - 1;
        if (endCol > maxCol) maxCol = endCol;
    }

    return maxCol;
}

/**
* @brief Remove a tile from a specified table set and index
* @param setIdx The index of the table set in the tableSets vector
* @param indexInTs The index of the tile within the specified table set
*/
void DebugGamePanel::removeTile(int setIdx, int indexInTs) {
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
* @brief Place a tile at the specified row and column
* @param row The row index
* @param col The column index
* @param tile The tile to be placed
* @return True if the tile was placed successfully, false otherwise
*/
bool DebugGamePanel::placeTile(int row, int col, const rummikub::common::Tile& tile) {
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
* @brief Remove a tile from the specified rack position
* @param row The row index
* @param col The column index
*/
void DebugGamePanel::removeRackTile(int row, int col) {
    if (row < 0 || row >= rackRows) return;
    if (col < 0 || col >= static_cast<int>(rackTiles[row].size())) return;

    rackTiles[row][col] = std::nullopt;

    computeRackDimensions();
    computeRackPos();
}

/**
* @brief Place a tile at the specified rack position
* @param row The row index
* @param col The column index
* @param tile The tile to be placed
* @return True if the tile was placed successfully, false otherwise
*/
void DebugGamePanel::placeRackTile(int row, int col, const rummikub::common::Tile& tile) {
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
}

/**
* @brief Adjust the number of rows based on the current number of columns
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
* @brief Ensure there is enough space for the specified column
* @param col The column index
*/
void DebugGamePanel::ensureSpace(int col) {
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

/// @brief Shrink the grid space if there is unused space
void DebugGamePanel::shrinkSpace() {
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


/// @brief Get the ordering value for a tile color
/// @param c The tile color
/// @return The ordering value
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

/// @brief Sort the rack tiles by number
void DebugGamePanel::sortRackByNumber() {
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

//// @brief Sort the rack tiles by color
void DebugGamePanel::sortRackByColor() {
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
* @brief Convert a tile color to a shockwave color
* @param c The tile color
* @return The corresponding shockwave color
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
* @brief Create a shockwave effect at the specified position with the given tile color
* @param row The row index
* @param col The column index
* @param tileColor The color of the tile
*/
void DebugGamePanel::createShockwave(int row, int col, rummikub::common::TileColor tileColor) {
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
* @brief Handle input events for the debug game panel
* @param event The input event to handle
* @param window The render window
*/
void DebugGamePanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Enter) {
                if (chatOpen && chatInputActive) {
                    if (!chatInputText.empty()) {
                        sendChatMessage(chatInputText);
                        chatInputText.clear();
                    }
                    return;
                }
            }


            if (key->code == sf::Keyboard::Key::Escape) {
                if (chatOpen) {
                    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));
                    chatOpen = false;
                    chatInputActive = false;
                } else {
                    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));
                    togglePauseMenu();
                }
                return;
            }

            if (key->code == sf::Keyboard::Key::Backspace && chatOpen && chatInputActive) {
                if (!chatInputText.empty()) {
                    chatInputText.pop_back();
                }
                return;
            }
        }
    }

    if (event.is<sf::Event::TextEntered>() && chatOpen && chatInputActive) {
        if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            uint32_t unicode = entered->unicode;

            if (unicode >= 32 && unicode != 127) {
                if (chatInputText.size() >= 200) {
                    uiController.setNotificationColor(sf::Color::Red);
                    uiController.displayNotification("Maximum text length is 200!");
                } else {
                    char c = static_cast<char>(unicode);
                    chatInputText.push_back(c);
                }
            }
        }
        return;
    }



    if (pauseMenuOpen) {
        resumeButton->handle_event(event, window);
        leaveButton->handle_event(event, window);
        return;
    }

    if (serverPausedGame || rackAnimationActive) return;

    if (event.is<sf::Event::MouseButtonPressed>()) {
        if (const auto* key = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (key->button == sf::Mouse::Button::Left) {
                sf::View view = window.getView();
                sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                sf::Vector2f mousePos = window.mapPixelToCoords(pixelPos, view);

                if (chatOpen) {
                    sf::FloatRect bgRec;

                    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("settingsWindow.png"))) {
                        float textureX = static_cast<float>(texture->getSize().x);
                        float textureY = static_cast<float>(texture->getSize().y);

                        const float scale   = 0.8f;
                        const float centerX = 960.f;
                        const float centerY = 540.f;

                        sf::Vector2f bgSize(textureX * scale, textureY * scale);
                        sf::Vector2f topLeft(centerX - bgSize.x / 2.f, centerY - bgSize.y / 2.f);

                        bgRec = sf::FloatRect(topLeft, bgSize);

                        const float fieldHeight       = 50.f;
                        const float fieldMarginX      = 60.f;
                        const float fieldMarginBottom = 40.f;

                        sf::FloatRect inputFieldRec(sf::Vector2f(bgRec.position.x + fieldMarginX + 60.f,
                            bgRec.position.y + bgRec.size.y - fieldMarginBottom - fieldHeight - 80.f),
                            sf::Vector2f(bgRec.size.x - 2.f * fieldMarginX - 120.f, fieldHeight));

                        if (bgRec.contains(mousePos)) {
                            chatInputActive = inputFieldRec.contains(mousePos);
                        } else {
                            uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));
                            chatOpen = false;
                            chatInputActive = false;
                        }

                        return;
                    }
                }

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