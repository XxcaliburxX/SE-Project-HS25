#include <iostream>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <sstream>
#include <cmath>

#include "client/panels/connectionPanel.h"
#include "client/panels/lobbylistPanel.h"
#include "client/clientApp.h"
#include "client/uiController.h"
#include "client/networkClient.h"
#include "common/message.h"
#include "common/playerInfo.h"
#include "client/panels/lobbyPanel.h"
#include "client/panels/button.h"

/**
* @file lobbyPanel.cpp
* @brief Implementation of the LobbyPanel class for the game lobby UI
*/

using rummikub::common::Message;
using rummikub::common::PlayerInfo;

/**
* @brief Constructs a LobbyPanel object
* @param uiController Reference to the UiController managing the UI
*/
LobbyPanel::LobbyPanel(UiController& uiController) : Panel(uiController) {

    // ===== PERFECTLY CENTERED LAYOUT (1920x1080) =====

    // Player list container - CENTER of screen
    // Center width: 700px, centered at x=960
    float playerListWidth = 700.f;
    float playerListHeight = 600.f;
    float playerListX = 960.f - (playerListWidth / 2.f);  // Center horizontally = 610
    float playerListY = 540.f - (playerListHeight / 2.f);  // Center vertically = 240

    playerListContainerRect = sf::FloatRect({playerListX, playerListY}, {playerListWidth, playerListHeight});

        // Settings rounded rectangle - LEFT side, SAME SIZE/POSITION as circle
    // Rectangle center at x=300, y=540, width=500 (diameter of circle), height=500
    float settingsBoxWidth = 500.f;
    float settingsBoxHeight = 500.f;
    float settingsBoxCenterX = 300.f;
    float settingsBoxCenterY = 540.f;

    // Position with center alignment (origin at center)
    settingsBackgroundRect = sf::FloatRect({settingsBoxCenterX - (settingsBoxWidth / 2.f), 
                                            settingsBoxCenterY - (settingsBoxHeight / 2.f)},
                                           {settingsBoxWidth, settingsBoxHeight});


    // Settings container - CENTERED inside the circle
    float fieldWidth = 180.f;
    float fieldHeight = 70.f;
    float padding = 42.f;

    
    // Center settings box inside rectangle
    float settingsBoxX = settingsBoxCenterX - (fieldWidth / 2.f);
    float settingsBoxY = settingsBoxCenterY - 140.f;  // Adjust for 3 fields

    settingsContainerRect = sf::FloatRect({settingsBoxX - 90.f, settingsBoxY - 50.f}, 
                                        {fieldWidth + 180.f, fieldHeight * 3.f + padding * 2.5f});

    roundsFieldSquare = sf::FloatRect({settingsBoxX, settingsBoxY}, {fieldWidth, fieldHeight});
    timerFieldSquare = sf::FloatRect({settingsBoxX, settingsBoxY + fieldHeight + padding}, {fieldWidth, fieldHeight});
    extremeToggleSquare = sf::FloatRect({settingsBoxX, settingsBoxY + 2 * (fieldHeight + padding)}, {fieldWidth, fieldHeight});

    // Buttons - RIGHT side, CENTERED vertically
    // Start button at y=405 (middle - 135)
    // Ready Up button at y=675 (middle + 135)
    // Gap of 270 with middle at 540
    float rightButtonX = 1650.f;
    float verticalMiddle = 540.f;
    float verticalGap = 135.f;

    startButton = std::make_unique<Button>(
        rightButtonX, verticalMiddle - verticalGap,  // y = 405
        0, 0,
        sf::Vector2f(0.32f, 0.32f),
        "title_button.png",
        "ui-click.mp3",
        "Start",
        [&]() { handleStartButtonLogic(); },
        uiController
    );

    
    addBotButton = std::make_unique<Button>(
        rightButtonX, verticalMiddle - verticalGap * 2.f,  // y = 270
        0, 0,
        sf::Vector2f(0.32f, 0.32f),
        "title_button.png",
        "ui-click.mp3",
        "Add Bot",
        [&]() { handleAddBotButtonLogic(); },
        uiController
    );
    

    readyUpButton = std::make_unique<Button>(
        rightButtonX, verticalMiddle + verticalGap,  // y = 675
        0, 0,
        sf::Vector2f(0.32f, 0.32f),  // SAME scale as Start
        "title_button.png",
        "ui-click.mp3",
        "Ready Up",
        [&]() { handleReadyUpButtonLogic(); },
        uiController
    );

    readyButton = std::make_unique<Button>(
        rightButtonX, verticalMiddle,
        0, 0,
        sf::Vector2f(0.32f, 0.32f),
        "title_button.png",
        "ui-click.mp3",
        "Ready",
        [&]() { handleReadyButtonLogic(); },
        uiController
    );

    // Back button - CENTERED at bottom
    backButton = std::make_unique<Button>(
        960.f, 960.f,
        0, 0,
        sf::Vector2f(0.32f, 0.32f),
        "title_button.png",
        "ui-click.mp3",
        "Back",
        [&]() { handleBackButtonLogic(); },
        uiController
    );

    // Leaderboard button - BIGGER to fit name
    leaderboardButton = std::make_unique<Button>(
        rightButtonX, 960.f,
        0, 0,
        sf::Vector2f(0.44f, 0.36f),  // BIGGER scale
        "title_button.png",
        "ui-click.mp3",
        "Leaderboard",
        [&]() { handleLeaderboardButtonLogic(); },
        uiController
    );

    chatButton = std::make_unique<Button>(300, 950, 0, 0, sf::Vector2f(0.28,0.28),
        "chatLogo.png", "ui-click.mp3", "", [&]() {
            uiController.getChatOverlay().toggleOpen();
        }, uiController);


    roundIndicator.size = {280.f, 80.f};

    sf::Vector2f roundCenter(300.f, 170.f);
    roundIndicator.position.x = roundCenter.x - roundIndicator.size.x * 0.5f;
    roundIndicator.position.y = roundCenter.y - roundIndicator.size.y * 0.5f;

    currentRound = 0;
    gameEnded = false;
}

/// @brief Called when entering the lobby panel
void LobbyPanel::on_enter() {
    playerReadyStatus.clear();
    readyAnimations.clear();
    isLocalPlayerReady = false;
    leaderboardRequested = false;
    showLeaderboard = false;

    if (uiController.inGame) {
        uiController.soundManager.stopAllMusic();
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("newLobbyMusic.mp3"));
        uiController.inLobby = true;
        uiController.inGame = false;
    } else {
        currentRound = 0;
        gameEnded = false;
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
        uiController.inLobby = true;
    }
    
    lobbyId = uiController.getClientApp()->getLocalLobbyId();
    lobbyName = uiController.getClientApp()->getLocalLobbyName();
    
    // Initialize lobby name - will be empty until server sends data
    // You can also use lobbyId as display name if lobbyName is empty
    if (lobbyName.empty()) {
        lobbyName = "Lobby " + lobbyId.substr(0, 8);  // Use first 8 chars of ID
    }

    // Request current player list
    NetworkClient* nc = uiController.getNetworkClient();
    if (nc && nc->isConnected()) {
        Message msg;
        msg.type = rummikub::common::MessageType::GETPLAYERSREQUEST;
        msg.payload = nlohmann::json::object();
        msg.payload["lobbyId"] = lobbyId;
        try {
            nc->sendMessage(msg);
        } catch (const std::exception& e) {
            std::cout << "LobbyPanel: failed to request players: " << e.what() << std::endl;
        }
    }
}


/// @brief Called when exiting the lobby panel
void LobbyPanel::on_exit() {
    readyButtonRects.clear();
}

/// @brief Updates the lobby panel state
void LobbyPanel::tick() {
    timeCursor += 1.f / 60.f;
    if (timeCursor > 0.5f) {
        showCursor = !showCursor;
        timeCursor = 0.f;
    }
    if(backButton) {
        backButton->tick();
    }
    if(startButton && isHost) {
        startButton->tick();
    }
    if(addBotButton && isHost) {
        addBotButton->tick();
    }
    if(readyUpButton) {
        readyUpButton->tick();
    }
    if(readyButton) {
        readyButton->tick();
    }
    if(leaderboardButton) {
        leaderboardButton->tick();
    }

    if (chatButton) {
        chatButton->tick();
    }

    uiController.getChatOverlay().tick(1.f / 60.f);

    // Update ready status animations
    const float dt = 1.f / 60.f;
    for (auto& kv : readyAnimations) {
        ReadyAnimState& anim = kv.second;
        if (!anim.active) continue;
        anim.timer += dt;
        if (anim.timer > 0.4f) { // animation lasts 0.4 seconds
            anim.active = false;
            anim.timer = 0.f;
        }
    }


}

/**
* @brief Draws the lobby panel
* @param window The SFML render window
*/
void LobbyPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // Draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(
        uiController.imageManager.getIdFromFilename("gradient.png"))) {
        sf::Sprite sprite(*texture);
        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));
        window.draw(sprite);
    }

    // Draw title with LOBBY NAME (not just "Lobby")
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    
    sf::Text title(*font);
    
    // Use actual lobby name, fallback to "Lobby"
    std::string lobbyDisplayName = !lobbyName.empty() ? lobbyName : "Lobby";
    title.setString(lobbyDisplayName);
    
    title.setCharacterSize(90);
    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin({titleBounds.position.x + titleBounds.size.x / 2.f,
                    titleBounds.position.y + titleBounds.size.y / 2.f});
    title.setPosition({960, 90});
    title.setFillColor(sf::Color(74, 36, 22));
    title.setOutlineColor(sf::Color(255, 255, 255));
    title.setOutlineThickness(5.f);
    window.draw(title);

        // Draw settings rounded rectangle (replaces circle)
    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;

        // Draw corner circles
        sf::CircleShape tl(radius);
        tl.setFillColor(fillColor);
        tl.setPosition(sf::Vector2f(x, y));
        window.draw(tl);

        sf::CircleShape tr(radius);
        tr.setFillColor(fillColor);
        tr.setPosition(sf::Vector2f(x + w - 2 * radius, y));
        window.draw(tr);

        sf::CircleShape bl(radius);
        bl.setFillColor(fillColor);
        bl.setPosition(sf::Vector2f(x, y + h - 2 * radius));
        window.draw(bl);

        sf::CircleShape br(radius);
        br.setFillColor(fillColor);
        br.setPosition(sf::Vector2f(x + w - 2 * radius, y + h - 2 * radius));
        window.draw(br);

        // Draw rectangles for straight sections
        sf::RectangleShape topRect(sf::Vector2f(w - 2 * radius, 2 * radius));
        topRect.setFillColor(fillColor);
        topRect.setPosition(sf::Vector2f(x + radius, y));
        window.draw(topRect);

        sf::RectangleShape bottomRect(sf::Vector2f(w - 2 * radius, 2 * radius));
        bottomRect.setFillColor(fillColor);
        bottomRect.setPosition(sf::Vector2f(x + radius, y + h - 2 * radius));
        window.draw(bottomRect);

        sf::RectangleShape leftRect(sf::Vector2f(2 * radius, h - 2 * radius));
        leftRect.setFillColor(fillColor);
        leftRect.setPosition(sf::Vector2f(x, y + radius));
        window.draw(leftRect);

        sf::RectangleShape rightRect(sf::Vector2f(2 * radius, h - 2 * radius));
        rightRect.setFillColor(fillColor);
        rightRect.setPosition(sf::Vector2f(x + w - 2 * radius, y + radius));
        window.draw(rightRect);
    };

    // Draw the three-layer rounded rectangle background
    roundedRectangle(settingsBackgroundRect, sf::Color(74, 36, 22), false);

    float padding = 15.f;
    sf::FloatRect middleRect({settingsBackgroundRect.position.x + padding,
                              settingsBackgroundRect.position.y + padding},
                             {settingsBackgroundRect.size.x - 2 * padding,
                              settingsBackgroundRect.size.y - 2 * padding});
    roundedRectangle(middleRect, sf::Color(254, 189, 59), false);

    float padding2 = 30.f;
    sf::FloatRect innerRect({settingsBackgroundRect.position.x + padding2,
                             settingsBackgroundRect.position.y + padding2},
                            {settingsBackgroundRect.size.x - 2 * padding2,
                             settingsBackgroundRect.size.y - 2 * padding2});
    roundedRectangle(innerRect, sf::Color(254, 233, 198), false);


    // Draw settings panel
    drawSettingsPanel(window);

    // Draw player list
    drawPlayerList(window);

    drawRoundIndicator(window);

    // Draw buttons
    if(backButton) {
        backButton->draw(window);
    }

    if(startButton && isHost) {
        startButton->draw(window);
    }

    if(addBotButton && isHost) {
        addBotButton->draw(window);
    }

    if(readyUpButton && isHost) {
        readyUpButton->draw(window);
    }

    if(readyButton && !isHost) {
        readyButton->draw(window);
    }

    if(leaderboardButton) {
        leaderboardButton->draw(window);
    }

    if(chatButton) {
        chatButton->draw(window);
    }

    if(showLeaderboard) {
        drawLeaderboardOverlay(window);
    }

    uiController.getChatOverlay().draw(window, 382, 880);
}

/**
* @brief Draws the settings panel within the lobby panel
* @param window The SFML render window
*/
void LobbyPanel::drawSettingsPanel(sf::RenderWindow& window) {
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));

    // Rounded rectangle helper
    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;

        sf::CircleShape tl(radius); tl.setFillColor(fillColor); tl.setPosition(sf::Vector2f(x, y)); window.draw(tl);
        sf::CircleShape tr(radius); tr.setFillColor(fillColor); tr.setPosition(sf::Vector2f(x + w - 2 * radius, y)); window.draw(tr);
        sf::CircleShape bl(radius); bl.setFillColor(fillColor); bl.setPosition(sf::Vector2f(x, y + h - 2 * radius)); window.draw(bl);
        sf::CircleShape br(radius); br.setFillColor(fillColor); br.setPosition(sf::Vector2f(x + w - 2 * radius, y + h - 2 * radius)); window.draw(br);

        sf::RectangleShape topRect(sf::Vector2f(w - 2 * radius, 2 * radius)); topRect.setFillColor(fillColor); topRect.setPosition(sf::Vector2f(x + radius, y)); window.draw(topRect);
        sf::RectangleShape bottomRect(sf::Vector2f(w - 2 * radius, 2 * radius)); bottomRect.setFillColor(fillColor); bottomRect.setPosition(sf::Vector2f(x + radius, y + h - 2 * radius)); window.draw(bottomRect);
        sf::RectangleShape leftRect(sf::Vector2f(2 * radius, h - 2 * radius)); leftRect.setFillColor(fillColor); leftRect.setPosition(sf::Vector2f(x, y + radius)); window.draw(leftRect);
        sf::RectangleShape rightRect(sf::Vector2f(2 * radius, h - 2 * radius)); rightRect.setFillColor(fillColor); rightRect.setPosition(sf::Vector2f(x + w - 2 * radius, y + radius)); window.draw(rightRect);
    };

    // Draw field helper
    auto drawField = [&](const sf::FloatRect& rec, const std::string& label, const std::string& value, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float padding = 6.f;

        roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), focused);
        roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}), focused ? sf::Color(255, 209, 63) : sf::Color(254, 189, 59), focused);
        roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, {w - 4 * padding, h - 4 * padding}), focused ? sf::Color(255, 255, 219) : sf::Color(254, 233, 198), focused);

        sf::Text lab(*font);
        lab.setString(label);
        lab.setCharacterSize(32);
        lab.setPosition(sf::Vector2f(x + 15, y - 45.f));
        lab.setFillColor(sf::Color::Black);
        lab.setOutlineColor(sf::Color::White);
        lab.setOutlineThickness(3.f);
        window.draw(lab);

        std::string display = value;
        if (focused && showCursor) display.push_back('|');
        sf::Text txt(*font);
        txt.setString(display);
        txt.setCharacterSize(28);
        txt.setPosition(sf::Vector2f(x + 75.f, y + 14.f));
        txt.setFillColor(sf::Color::Black);
        window.draw(txt);
    };

    // Draw container background (removed - no container, just fields in circle)

    // Draw "Settings" label at TOP of circle
    sf::Text settingsLabel(*font);
    settingsLabel.setString("Settings");
    settingsLabel.setCharacterSize(44);
    settingsLabel.setPosition(sf::Vector2f(230.f, 265.f));  // Top of circle
    settingsLabel.setFillColor(sf::Color::Black);
    settingsLabel.setOutlineColor(sf::Color::White);
    settingsLabel.setOutlineThickness(3.f);
    window.draw(settingsLabel);

    // Draw input fields
    drawField(roundsFieldSquare, "# of Rounds", std::to_string(settingsRounds), focusedSettingField == 0);
    drawField(timerFieldSquare, "Timer Length", std::to_string(settingsTimerLength), focusedSettingField == 1);

    // Extreme mode toggle field
    sf::Vector2f position = extremeToggleSquare.position;
    sf::Vector2f size = extremeToggleSquare.size;
    float x = position.x;
    float y = position.y;
    float w = size.x;
    float h = size.y;
    float padding = 6.f;
    bool focused = focusedSettingField == 2;

    roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), focused);
    roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}),
                    focused ? sf::Color(255, 209, 63) : sf::Color(254, 189, 59), focused);
    roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding},
                                  {w - 4 * padding, h - 4 * padding}),
                    focused ? sf::Color(255, 255, 219) : sf::Color(254, 233, 198), focused);

    sf::Text lab(*font);
    lab.setString("Extreme Mode");
    lab.setCharacterSize(28);
    lab.setPosition(sf::Vector2f(x + 15, y - 40.f));
    lab.setFillColor(sf::Color::Black);
    lab.setOutlineColor(sf::Color::White);
    lab.setOutlineThickness(3.f);
    window.draw(lab);

    std::string toggleText = settingsExtremeMode ? "ON" : "OFF";
    sf::Color toggleColor = settingsExtremeMode ? sf::Color::Green : sf::Color::Red;
    sf::Text txt(*font);
    txt.setString(toggleText);
    txt.setCharacterSize(28);
    txt.setPosition(sf::Vector2f(x + 70.f, y + 14.f));
    txt.setFillColor(toggleColor);
    window.draw(txt);
}

/**
* @brief Draws the player list within the lobby panel
* @param window The SFML render window
*/
void LobbyPanel::drawPlayerList(sf::RenderWindow& window) {
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));

    // Draw container background
    sf::RectangleShape containerBg(playerListContainerRect.size);
    containerBg.setPosition(playerListContainerRect.position);
    containerBg.setFillColor(sf::Color(220, 200, 160));
    containerBg.setOutlineColor(sf::Color(150, 130, 100));
    containerBg.setOutlineThickness(3.f);
    window.draw(containerBg);

    // Draw title
    sf::Text listTitle(*font);
    listTitle.setString("Players in Lobby");
    listTitle.setCharacterSize(48);
    listTitle.setPosition(sf::Vector2f(playerListContainerRect.position.x + 5,
                                       playerListContainerRect.position.y - 70));
    listTitle.setFillColor(sf::Color::Black);
    listTitle.setOutlineColor(sf::Color::White);
    listTitle.setOutlineThickness(3.f);
    window.draw(listTitle);

    readyButtonRects.clear();

    // Draw each player
    float currentY = playerListContainerRect.position.y + 30.f;
    int playerIndex = 0;

    for (const auto& player : currentPlayers) {
        if (playerIndex >= 6) break;

        float itemHeight = 70.f;
        if (currentY + itemHeight > playerListContainerRect.position.y + playerListContainerRect.size.y - 20) {
            break;
        }

        // Player item background
        sf::FloatRect itemRect({playerListContainerRect.position.x + 15, currentY},
                               {playerListContainerRect.size.x - 30, itemHeight});
        sf::RectangleShape itemBg(itemRect.size);
        itemBg.setPosition(itemRect.position);
        //itemBg.setFillColor(sf::Color(240, 220, 180));
        // Host gets violet tint, regular players get cream
        if (player.id == hostId) {
            itemBg.setFillColor(sf::Color(230, 200, 240));  // Subtle violet tint
        } else {
            itemBg.setFillColor(sf::Color(240, 220, 180));  // Regular cream
        }
        itemBg.setOutlineColor(sf::Color::Black);
        itemBg.setOutlineThickness(2.f);
        window.draw(itemBg);

        // player avatar
        float avatarSize = 60.f;
        float avatarCenterX = itemRect.position.x + 35.f;
        float avatarCenterY = itemRect.position.y + itemRect.size.y / 2;

        if (!player.avatar.empty()) {
            const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename(player.avatar));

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

        // Player name - BIGGER FONT
        sf::Text playerName(*font);
        playerName.setString(player.name);
        playerName.setCharacterSize(38);
        playerName.setPosition(sf::Vector2f(itemRect.position.x + 75, itemRect.position.y + 9));

        if (player.id == localPlayerId) {
            playerName.setFillColor(sf::Color::Cyan);
            playerName.setOutlineColor(sf::Color::Black);
            playerName.setOutlineThickness(2.f);
        } else {
            playerName.setFillColor(sf::Color::Black);
            playerName.setOutlineColor(sf::Color::White);
            playerName.setOutlineThickness(2.f);
        }

        window.draw(playerName);

        // Host indicator (violet badge)
        if (player.id == hostId) {
            sf::CircleShape hostBadge(12.f);
            hostBadge.setFillColor(sf::Color(200, 100, 255));
            hostBadge.setOutlineColor(sf::Color::Black);
            hostBadge.setOutlineThickness(1.f);
            hostBadge.setPosition(sf::Vector2f(itemRect.position.x + 590,
                                              itemRect.position.y + 24));
            window.draw(hostBadge);

            sf::Text hostLabel(*font);
            hostLabel.setString("H");
            hostLabel.setCharacterSize(18);
            hostLabel.setFillColor(sf::Color::White);
            sf::FloatRect hostLabelBounds = hostLabel.getLocalBounds();
            hostLabel.setOrigin({hostLabelBounds.position.x + hostLabelBounds.size.x / 2.f,
                                hostLabelBounds.position.y + hostLabelBounds.size.y / 2.f});
            hostLabel.setPosition(sf::Vector2f(itemRect.position.x + 602,
                                             itemRect.position.y + 36));
            window.draw(hostLabel);
        }

        // Ready status indicator (single green/grey circle on the right)
        // Ready status indicator (single green/grey circle on the right)
        float baseRadius = 10.f;
        float readyIndicatorX = itemRect.position.x + itemRect.size.x - 80;
        float readyIndicatorY = itemRect.position.y + 28;

        // HOST is always ready
        bool isReady = (player.id == hostId) ? true :
                    (playerReadyStatus.count(player.id) > 0 && playerReadyStatus.at(player.id));

        // Animation: small pulse when ready state changes
        float scale = 1.f;
        unsigned char alpha = 255;

        auto animIt = readyAnimations.find(player.id);
        if (animIt != readyAnimations.end() && animIt->second.active) {
            const ReadyAnimState& anim = animIt->second;
            // t in [0,1]
            float t = std::min(anim.timer / 0.4f, 1.f);
            // Ease-out pulse: starts big then shrinks
            scale = 1.0f + 0.4f * (1.f - t);       // from 1.4 -> 1.0
            alpha = static_cast<unsigned char>(255 - 80 * t); // slight fade
        }

        sf::CircleShape readyIndicator(baseRadius * scale);
        readyIndicator.setFillColor(isReady ? sf::Color(0, 200, 0, alpha)
                                            : sf::Color(150, 150, 150, alpha));
        readyIndicator.setOutlineColor(sf::Color::Black);
        readyIndicator.setOutlineThickness(1.f);
        // Position so that the circle stays centered while scaling
        readyIndicator.setPosition(sf::Vector2f(
            readyIndicatorX - baseRadius * (scale - 1.f) + 40.f,
            readyIndicatorY - baseRadius * (scale - 1.f) - 1.8f
        ));

        window.draw(readyIndicator);

        currentY += itemHeight + 10.f;
        playerIndex++;
    }

    if (currentPlayers.empty()) {
        sf::Text noPlayers(*font);
        noPlayers.setString("Waiting for players...");
        noPlayers.setCharacterSize(20);
        noPlayers.setPosition(sf::Vector2f(playerListContainerRect.position.x + 50,
                                          playerListContainerRect.position.y + 150));
        noPlayers.setFillColor(sf::Color::Blue);
        window.draw(noPlayers);
    }
}

/**
* @brief Handles SFML events for the lobby panel
* @param event The SFML event to handle
* @param window The SFML render window
*/
void LobbyPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (showLeaderboard && event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->scancode == sf::Keyboard::Scan::Escape) {
                showLeaderboard = false;
                std::cout << "LobbyPanel: leaderboard hidden via Escape" << std::endl;
                return;
            }
        }
    }

    uiController.getChatOverlay().handle_event(event, window);

    if (showLeaderboard || uiController.getChatOverlay().isOpen()) return;
    
    if (backButton) {
        backButton->handle_event(event, window);
    }

    if (startButton && isHost) {
        startButton->handle_event(event, window);
    }
    if (addBotButton && isHost) {
        addBotButton->handle_event(event, window);
    }

    if (readyUpButton && isHost) {
        readyUpButton->handle_event(event, window);
    }

    if (readyButton && !isHost) {
        readyButton->handle_event(event, window);
    }

    if (leaderboardButton) {
        leaderboardButton->handle_event(event, window);
    }

    if (chatButton) {
        chatButton->handle_event(event, window);
    }

      //COPY-PASTED EVENT HANDLING FROM CONNECTIONPANEL - THIS IS THE EXACT PATTERN THAT WORKS
    if (event.is<sf::Event::MouseButtonPressed>()) {
        sf::View view = window.getView();
        // sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        // sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, view);
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);

        //Only host can edit settings
        if (isHost) {
            if (roundsFieldSquare.contains(worldPos)) {
                focusedSettingField = 0;
            } else if (timerFieldSquare.contains(worldPos)) {
                focusedSettingField = 1;
            } else if (extremeToggleSquare.contains(worldPos)) {
                focusedSettingField = 2;
            } else {
                focusedSettingField = -1;
            }
        }
    }
    //     // Handle ready button clicks for non-host players
    //     if (!isHost) {
    //         for (size_t i = 0; i < readyButtonRects.size(); ++i) {
    //             if (readyButtonRects[i].contains(worldPos)) {
    //                 bool currentReady = playerReadyStatus.count(localPlayerId) > 0 && 
    //                                    playerReadyStatus[localPlayerId];
    //                 sendReadyStatusUpdate(!currentReady);
    //                 break;
    //             }
    //         }
    //     }
    // }

    // Handle text input - EXACT PATTERN FROM CONNECTIONPANEL
    if (event.is<sf::Event::TextEntered>() && focusedSettingField != -1 && isHost) {
        if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            uint32_t unicode = entered->unicode;

            if (unicode >= 32 && unicode != 127) {
                std::string* currInput = nullptr;

                switch (focusedSettingField) {
                    case 0: 
                        if (unicode >= 48 && unicode <= 57) {  // Only digits
                            if (std::to_string(settingsRounds).length() < 2) {
                                settingsRounds = settingsRounds * 10 + (unicode - 48);
                                if (settingsRounds > 99) settingsRounds = 99;
                                sendSettingsUpdate();
                            }
                        }
                        break;
                    case 1:
                        if (unicode >= 48 && unicode <= 57) {  // Only digits
                            if (std::to_string(settingsTimerLength).length() < 3) {
                                settingsTimerLength = settingsTimerLength * 10 + (unicode - 48);
                                if (settingsTimerLength > 999) settingsTimerLength = 999;
                                sendSettingsUpdate();
                            }
                        }
                        break;
                    case 2:
                        // Ignore text input for toggle
                        break;
                }
            }
        }
    }

    // Handle backspace - EXACT PATTERN FROM CONNECTIONPANEL
    if (event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Backspace && focusedSettingField != -1 && isHost) {
                switch (focusedSettingField) {
                    case 0: 
                        if (settingsRounds > 0) {
                            settingsRounds = settingsRounds / 10;
                            sendSettingsUpdate();
                        }
                        break;
                    case 1:
                        if (settingsTimerLength > 0) {
                            settingsTimerLength = settingsTimerLength / 10;
                            sendSettingsUpdate();
                        }
                        break;
                    case 2:
                        break;
                }
            }
            // Toggle extreme mode with Enter
            else if (key->code == sf::Keyboard::Key::Enter && isHost) {
                if (focusedSettingField == 2) {
                    settingsExtremeMode = !settingsExtremeMode;
                    sendSettingsUpdate();
                } else {
                    sendSettingsUpdate();
                }
            }
        }
    }
}

/// @brief Logic for when the back button is pressed
void LobbyPanel::handleBackButtonLogic() {
    NetworkClient* nc = uiController.getNetworkClient();
    if (nc) {
        if (nc->isConnected()) {
            // send leave lobby before leaving, like ConnectionPanel
            Message msg;
            msg.type = rummikub::common::MessageType::SENDLEAVELOBBY;

            nlohmann::json payload;
            // use the same lobby id that LobbyPanel tracks (or from ClientApp)
            if (!lobbyId.empty()) {
                payload["lobbyId"] = lobbyId;
            } else if (auto* app = uiController.getClientApp()) {
                payload["lobbyId"] = app->getLocalLobbyId();
            }
            msg.payload = payload;

            try {
                bool success = nc->sendMessage(msg);
                if (!success) {
                    std::cout << "LobbyPanel: could not send SENDLEAVELOBBY" << std::endl;
                } else {
                    std::cout << "LobbyPanel: sent SENDLEAVELOBBY" << std::endl;
                }
            } catch (const std::exception& e) {
                uiController.setNotificationColor(sf::Color::Red);
                uiController.displayNotification(std::string("Send failed: ") + e.what());
            }
        }
    }

    // Now decide where to go based on host vs player
    if (isHost) {
        // Host: go back to connection panel (host side)
        uiController.switchToPanel("connection");
    } else {
        // Joined player: go back to lobby list panel
        uiController.switchToPanel("lobbylist");
    }
}

/// @brief Logic for when the start button is pressed
void LobbyPanel::handleStartButtonLogic() {
    if (!isHost) return; // Only host can start the game

    for (const auto& player : currentPlayers) {
        if (!player.isHost && !player.isReady) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Not all players are ready!");
            return;
        }
    }

    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc) return;
    if (!nc->isConnected()) return;

    Message msg;
    msg.type = rummikub::common::MessageType::GAMESTART;
    msg.payload = nlohmann::json::object();
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();

    try {
        nc->sendMessage(msg);
        std::cout << "LobbyPanel: sent start game request" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send start game request: " << e.what() << std::endl;
    }
}

/// @brief Logic for when the add bot button is pressed
void LobbyPanel::handleAddBotButtonLogic() {
    if (!isHost) return; // Only host can start the game
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc) return;
    if (!nc->isConnected()) return;

    Message msg;
    msg.type = rummikub::common::MessageType::ADDBOTPLAYER;
    msg.payload = nlohmann::json::object();
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();
    msg.payload["difficulty"] = 0; // default difficulty

    try {
        nc->sendMessage(msg);
        std::cout << "LobbyPanel: sent add bot request" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send add bot request: " << e.what() << std::endl;
    }
}


/// @brief Logic for when the ready-up button is pressed
void LobbyPanel::handleReadyUpButtonLogic() {
    if (!isHost) return;  // Only host can send ready-up signal
    
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc || !nc->isConnected()) return;
    
    Message msg;
    msg.type = rummikub::common::MessageType::NOTIFYREADYUP;
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();
    
    try {
        nc->sendMessage(msg);
        std::cout << "LobbyPanel: sent NOTIFYREADYUP signal to all players" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send NOTIFYREADYUP: " << e.what() << std::endl;
    }
}

/// @brief Logic for when the ready button is pressed
void LobbyPanel::handleReadyButtonLogic() {
    if (isHost) return;  // Only non-host players can use this
    
    // Toggle ready status
    isLocalPlayerReady = !isLocalPlayerReady;
    
    // Send ready status to server
    sendReadyStatusUpdate(isLocalPlayerReady);
}


/// @brief Called when a "Ready Up!" broadcast is received from the host
void LobbyPanel::onReadyUpBroadcast() {
    // Host sent a "Ready Up!" signal to all players
    std::cout << "LobbyPanel: Host says READY UP!" << std::endl;
    
    // Show notification to player
    uiController.setNotificationColor(sf::Color::Green);
    uiController.displayNotification("Host says: Ready Up!");
    
    // Optional: Play a sound effect
    // uiController.soundManager.play(uiController.soundManager.getIdFromFilename("readyup.mp3"));
}

/// @brief Logic for when the leaderboard button is pressed
void LobbyPanel::handleLeaderboardButtonLogic() {
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc || !nc->isConnected()) return;

    // First time: request from server
    if (leaderboardData.empty()) {
        Message msg;
        msg.type = rummikub::common::MessageType::GETLEADERBOARD;
        msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();

        try {
            nc->sendMessage(msg);
            std::cout << "LobbyPanel: requested leaderboard" << std::endl;
            leaderboardRequested = true;
        } catch (const std::exception& e) {
            std::cout << "LobbyPanel: failed to request leaderboard: " << e.what() << std::endl;
        }
    } else {
        // Later presses: just toggle visibility
        showLeaderboard = !showLeaderboard;
        std::cout << "LobbyPanel: leaderboard " << (showLeaderboard ? "shown" : "hidden") << std::endl;
    }
}

/**
* @brief Called when a leaderboard broadcast is received from the server
* @param entries The leaderboard entries
*/
void LobbyPanel::onLeaderboardBroadcast(const std::vector<LeaderboardEntry>& entries) {
    leaderboardData = entries;

    if (leaderboardRequested) {
        showLeaderboard = true;
        leaderboardRequested = false;
    }
    
    std::cout << "LobbyPanel: received leaderboard with " << entries.size() << " players" << std::endl;
    for (const auto& entry : entries) {
        std::cout << "  - " << entry.playerName << ": " << entry.totalScore << " points" << std::endl;
    }
}

/**
* @brief Creates/Draws the leaderboard overlay
* @param window The SFML render window
*/
void LobbyPanel::drawLeaderboardOverlay(sf::RenderWindow& window) {
    // Fullscreen semi-transparent overlay
    sf::RectangleShape overlay(sf::Vector2f(1920.f, 1080.f));
    overlay.setFillColor(sf::Color(0, 0, 0, 200));  // Dark, 80% opaque
    window.draw(overlay);

    // Table geometry
    float tableX      = 200.f;
    float tableY      = 120.f;
    float tableWidth  = 1520.f;
    float tableHeight = 840.f;

    sf::RectangleShape tableBackground(sf::Vector2f(tableWidth, tableHeight));
    tableBackground.setPosition(sf::Vector2f(tableX, tableY));
    tableBackground.setFillColor(sf::Color(40, 40, 40, 230));  // Slightly darker
    tableBackground.setOutlineColor(sf::Color(255, 255, 255, 180));
    tableBackground.setOutlineThickness(2.f);
    window.draw(tableBackground);

    // Font
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) {
        std::cout << "LobbyPanel: drawLeaderboardOverlay - font not found" << std::endl;
        return;
    }

    // Title
    sf::Text title(*font);
    title.setString("Leaderboard");
    title.setCharacterSize(64);
    title.setFillColor(sf::Color::White);
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(3.f);
    title.setPosition(sf::Vector2f(tableX + 24.f, tableY + 16.f));
    window.draw(title);

    // Subtitle
    sf::Text subtitle(*font);
    subtitle.setString("Scores in this lobby");
    subtitle.setCharacterSize(24);
    subtitle.setFillColor(sf::Color(200, 200, 200));
    subtitle.setOutlineColor(sf::Color::Black);
    subtitle.setOutlineThickness(2.f);
    subtitle.setPosition(sf::Vector2f(tableX + 28.f, tableY + 80.f));
    window.draw(subtitle);

    // Layout metrics
    float headerTopY   = tableY + 130.f;
    float headerHeight = 40.f;
    float rowHeight    = 48.f;
    float leftPadding  = 30.f;

    // Columns: [PlayerName] [R1..Rn] [Total]
    float nameColWidth     = 260.f;
    float numericAreaWidth = tableWidth - leftPadding * 2.f - nameColWidth;
    float numericColWidth  = (numRounds + 1 > 0)
        ? numericAreaWidth / static_cast<float>(numRounds + 1)
        : 100.f;

    float nameColX   = tableX + leftPadding;
    float firstNumX  = nameColX + nameColWidth;

    // Header background bar
    sf::RectangleShape headerBg(sf::Vector2f(tableWidth - leftPadding * 2.f, headerHeight + 10.f));
    headerBg.setPosition(sf::Vector2f(tableX + leftPadding, headerTopY - 5.f));
    headerBg.setFillColor(sf::Color(60, 60, 60, 240));
    window.draw(headerBg);

    // Header text
    sf::Text headerText(*font);
    headerText.setCharacterSize(26);
    headerText.setFillColor(sf::Color::White);

    // "Player" header
    headerText.setString("Player");
    headerText.setPosition(sf::Vector2f(nameColX, headerTopY));
    window.draw(headerText);

    // Round headers (centered in each numeric column)
    for (int i = 0; i < numRounds; ++i) {
        std::string label = "R" + std::to_string(i + 1);
        headerText.setString(label);
        sf::FloatRect hb = headerText.getLocalBounds();
        float colCenterX = firstNumX + numericColWidth * (i + 0.5f);
        float headerX = colCenterX - (hb.size.x / 2.f);
        headerText.setPosition(sf::Vector2f(headerX, headerTopY));
        window.draw(headerText);
    }

    // "Total" header
    headerText.setString("Total");
    sf::FloatRect totalBounds = headerText.getLocalBounds();
    float totalCenterX = firstNumX + numericColWidth * (numRounds + 0.5f);
    float totalHeaderX = totalCenterX - (totalBounds.size.x / 2.f);
    headerText.setPosition(sf::Vector2f(totalHeaderX, headerTopY));
    window.draw(headerText);

    // Separator line under header
    sf::RectangleShape headerSeparator(sf::Vector2f(tableWidth - leftPadding * 2.f, 2.f));
    headerSeparator.setPosition(sf::Vector2f(tableX + leftPadding, headerTopY + headerHeight + 4.f));
    headerSeparator.setFillColor(sf::Color(200, 200, 200, 200));
    window.draw(headerSeparator);

    // Vertical column separators (numeric columns only)
    sf::RectangleShape colSep;
    colSep.setFillColor(sf::Color(120, 120, 120, 120));
    colSep.setSize(sf::Vector2f(1.f, tableHeight - (headerTopY - tableY) - 80.f));

    for (int i = 0; i < numRounds + 1; ++i) { // rounds + total
        float colX = firstNumX + numericColWidth * i;
        colSep.setPosition(sf::Vector2f(colX, headerTopY + headerHeight + 6.f));
        window.draw(colSep);
    }

    // Text for cells
    sf::Text nameText(*font);
    nameText.setCharacterSize(22);
    nameText.setFillColor(sf::Color::White);

    sf::Text valueText(*font);
    valueText.setCharacterSize(20);
    valueText.setFillColor(sf::Color::White);

    // Local player highlight + sorting
    ClientApp* app = uiController.getClientApp();
    int localId = app ? app->getLocalId() : -1;

    // Sort a copy of the leaderboard by totalScore descending
    std::vector<LeaderboardEntry> sorted = leaderboardData;
    std::sort(sorted.begin(), sorted.end(),
              [](const LeaderboardEntry& a, const LeaderboardEntry& b) {
                  return a.totalScore > b.totalScore;
              });

    // Rows
    for (size_t i = 0; i < sorted.size(); ++i) {
        float rowTopY = headerTopY + headerHeight + 10.f + rowHeight * static_cast<float>(i);
        const auto& entry = sorted[i];

        // Stripe background
        sf::RectangleShape rowBg(sf::Vector2f(tableWidth - leftPadding * 2.f, rowHeight));
        rowBg.setPosition(sf::Vector2f(tableX + leftPadding, rowTopY));
        if (i % 2 == 0) {
            rowBg.setFillColor(sf::Color(55, 55, 55, 230));
        } else {
            rowBg.setFillColor(sf::Color(45, 45, 45, 230));
        }

        // Highlight local player
        if (entry.playerId == localId) {
            rowBg.setFillColor(sf::Color(70, 70, 70, 240));
        }

        window.draw(rowBg);

        // Player name
        nameText.setString(entry.playerName);
        nameText.setFillColor(entry.playerId == localId
                              ? sf::Color::Cyan
                              : sf::Color::White);
        nameText.setPosition(sf::Vector2f(nameColX, rowTopY + 8.f));
        window.draw(nameText);

        // Round scores
        for (size_t j = 0; j < entry.roundScores.size() && j < static_cast<size_t>(numRounds); ++j) {
            int score = entry.roundScores[j];

            // Color coding by value
            if (score >= 30) {
                valueText.setFillColor(sf::Color(0, 220, 0));       // high
            } else if (score <= 10) {
                valueText.setFillColor(sf::Color(220, 80, 80));     // low
            } else {
                valueText.setFillColor(sf::Color::White);
            }

            valueText.setString(std::to_string(score));
            sf::FloatRect vb = valueText.getLocalBounds();
            float colCenterX = firstNumX + numericColWidth * (j + 0.5f);
            float valueX = colCenterX - (vb.size.x / 2.f);
            valueText.setPosition(sf::Vector2f(valueX, rowTopY + 10.f));
            window.draw(valueText);
        }

        // Total score (highlighted)
        valueText.setFillColor(sf::Color(255, 220, 50)); // yellow
        valueText.setString(std::to_string(entry.totalScore));
        sf::FloatRect tb2 = valueText.getLocalBounds();
        float totalCenterXRow = firstNumX + numericColWidth * (numRounds + 0.5f);
        float totalXRow = totalCenterXRow - (tb2.size.x / 2.f);
        valueText.setPosition(sf::Vector2f(totalXRow, rowTopY + 10.f));
        window.draw(valueText);

        valueText.setFillColor(sf::Color::White);
    }

    // Bottom hint
    sf::Text closeText(*font);
    closeText.setString("Press Esc to close");
    closeText.setCharacterSize(18);
    closeText.setFillColor(sf::Color(180, 180, 180));
    closeText.setOutlineColor(sf::Color::Black);
    closeText.setOutlineThickness(2.f);
    closeText.setPosition(sf::Vector2f(tableX + leftPadding, tableY + tableHeight - 40.f));
    window.draw(closeText);
}

/// @brief Sends updated lobby settings to the server
void LobbyPanel::sendSettingsUpdate() {
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc || !nc->isConnected()) return;

    Message msg;
    msg.type = rummikub::common::MessageType::UPDATESETTINGS;
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();
    msg.payload["settingsRound"] = settingsRounds;
    msg.payload["settingsTimer"] = settingsTimerLength;
    msg.payload["settingsExtreme"] = settingsExtremeMode;

    try {
        nc->sendMessage(msg);
        std::cout << "LobbyPanel: sent settings update" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send settings: " << e.what() << std::endl;
    }
}

/**
* @brief Sends updated ready status to the server
* @param isReady The new ready status of the local player
*/
void LobbyPanel::sendReadyStatusUpdate(bool isReady) {
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc || !nc->isConnected()) return;
    
    Message msg;
    msg.type = rummikub::common::MessageType::READYSTATUS;
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();
    msg.payload["isReady"] = isReady;
    
    try {
        nc->sendMessage(msg);
        std::cout << "LobbyPanel: sent ready status: " << (isReady ? "READY" : "NOT_READY") << " for lobby " << lobbyId << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send ready status: " << e.what() << std::endl;
    }
}

/**
* @brief Called when the player list is updated from the server
* @param players The updated list of players
* @param newHostId The ID of the new host player
*/
void LobbyPanel::onPlayerListUpdate(const std::vector<PlayerInfo>& players, int newHostId) {
    
    ClientApp* app = uiController.getClientApp();
    if (app) {
        localPlayerName = app->getLocalName();
        localPlayerId = app->getLocalId();
        lobbyId = app->getLocalLobbyId();
        lobbyName = app->getLocalLobbyName();
        
        std::cout << "LobbyPanel::on_enter() - localPlayerId=" << localPlayerId 
                  << ", localPlayerName=" << localPlayerName << std::endl;
    }
    
    // --- Detect joins and leaves (compare previousPlayers vs players) ---
    std::set<int> prevIds;
    std::set<int> newIds;

    for (const auto& p : previousPlayers) {
        prevIds.insert(p.id);
    }
    for (const auto& p : players) {
        newIds.insert(p.id);
    }

    // Player joined: in newIds but not in prevIds
    for (int id : newIds) {
        if (!prevIds.count(id)) {
            std::cout << "LobbyPanel: player " << id << " joined lobby\n";
            int snd = uiController.soundManager.getIdFromFilename("clink.mp3");
            if (snd >= 0) {
                uiController.soundManager.play(snd);
            }
        }
    }

    // Player left: in prevIds but not in newIds
    for (int id : prevIds) {
        if (!newIds.count(id)) {
            std::cout << "LobbyPanel: player " << id << " left lobby\n";
            int snd = uiController.soundManager.getIdFromFilename("impactsound.mp3");
            if (snd >= 0) {
                uiController.soundManager.play(snd);
            }
        }
    }

    // --- Normal host / player update logic ---
    hostId = newHostId;
    isHost = (localPlayerId == hostId);
    currentPlayers = players;

    playerReadyStatus.clear();

    for (const auto& p : players) {
        playerReadyStatus[p.id] = p.isReady;
    }

    isLocalPlayerReady = playerReadyStatus.count(localPlayerId) > 0 && playerReadyStatus[localPlayerId];

    std::sort(currentPlayers.begin(), currentPlayers.end(),
        [this](const PlayerInfo& a, const PlayerInfo& b) {
            if (a.id == hostId) return true;
            if (b.id == hostId) return false;
            return a.id < b.id;
        });

    std::cout << "LobbyPanel::onPlayerListUpdate() - hostId=" << hostId
            << ", I am " << (isHost ? "HOST" : "PLAYER") << std::endl;

    // Save snapshot for next comparison
    previousPlayers = players;
}

/**
* @brief Called when the lobby settings are updated from the server
* @param rounds The number of rounds
* @param timerLength The timer length per turn
* @param extremeMode Whether extreme mode is enabled
*/
void LobbyPanel::onSettingsUpdate(int rounds, int timerLength, bool extremeMode) {
    settingsRounds = rounds;
    settingsTimerLength = timerLength;
    settingsExtremeMode = extremeMode;
    numRounds = rounds; // Update for leaderboard display

    leaderboardData.clear();
    leaderboardRequested = false;
    showLeaderboard     = false;
}

/**
* @brief Called when the ready status of players is updated from the server
* @param readyStatus A map of player IDs to their ready status
*/
void LobbyPanel::onReadyStatusUpdate(const std::map<int, bool>& readyStatus) {
    playerReadyStatus = readyStatus;
    
    std::cout << "LobbyPanel::onReadyStatusUpdate() - updating " << readyStatus.size() << " players" << std::endl;
    
    // Update the current players' ready states
    for (auto& player : currentPlayers) {
        auto it = readyStatus.find(player.id);
        if (it != readyStatus.end()) {
            bool oldReady = player.isReady;
            bool newReady = it->second;
            player.isReady = newReady;

            std::cout << "LobbyPanel: updated player " << player.id << " ("
                    << player.name << ") ready=" << newReady << std::endl;

            // Start pulse animation if state changed
            if (newReady != oldReady) {
                ReadyAnimState& anim = readyAnimations[player.id];
                anim.timer = 0.f;
                anim.active = true;
            }
        }
    }

}

void LobbyPanel::onRoundEnded(int roundNumber) {
    gameEnded = false;
    currentRound = roundNumber;
}

void LobbyPanel::onGameEnded() {
    gameEnded = true;
}

void LobbyPanel::drawRoundIndicator(sf::RenderWindow& window) {
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));

    if (!font) return;

    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;

        (void)focused;

        sf::CircleShape tl(radius); tl.setFillColor(fillColor); tl.setPosition(sf::Vector2f(x, y)); window.draw(tl);
        sf::CircleShape tr(radius); tr.setFillColor(fillColor); tr.setPosition(sf::Vector2f(x + w - 2 * radius, y)); window.draw(tr);
        sf::CircleShape bl(radius); bl.setFillColor(fillColor); bl.setPosition(sf::Vector2f(x, y + h - 2 * radius)); window.draw(bl);
        sf::CircleShape br(radius); br.setFillColor(fillColor); br.setPosition(sf::Vector2f(x + w - 2 * radius, y + h - 2 * radius)); window.draw(br);

        sf::RectangleShape topRect(sf::Vector2f(w - 2 * radius, 2 * radius)); topRect.setFillColor(fillColor); topRect.setPosition(sf::Vector2f(x + radius, y)); window.draw(topRect);
        sf::RectangleShape bottomRect(sf::Vector2f(w - 2 * radius, 2 * radius)); bottomRect.setFillColor(fillColor); bottomRect.setPosition(sf::Vector2f(x + radius, y + h - 2 * radius)); window.draw(bottomRect);
        sf::RectangleShape leftRect(sf::Vector2f(2 * radius, h - 2 * radius)); leftRect.setFillColor(fillColor); leftRect.setPosition(sf::Vector2f(x, y + radius)); window.draw(leftRect);
        sf::RectangleShape rightRect(sf::Vector2f(2 * radius, h - 2 * radius)); rightRect.setFillColor(fillColor); rightRect.setPosition(sf::Vector2f(x + w - 2 * radius, y + radius)); window.draw(rightRect);
    };

    sf::Vector2f position = roundIndicator.position;
    sf::Vector2f size = roundIndicator.size;
    float x = position.x;
    float y = position.y;
    float w = size.x;
    float h = size.y;
    float padding = 6.f;

    roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), false);
    roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}), sf::Color(254, 189, 59), false);
    roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, {w - 4 * padding, h - 4 * padding}), sf::Color(254, 233, 198), false);

    // Decide label
    std::string label;
    if (gameEnded) {
        label = "Game End";
    } else if (currentRound <= 0) {
        label = "Pre-Game";
    } else {
        std::ostringstream os;
        os << "Round " << currentRound;
        label = os.str();
    }

    sf::Text txt(*font);
    txt.setString(label);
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



