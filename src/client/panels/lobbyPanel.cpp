#include <iostream>
#include <algorithm>
#include <sstream>
#include <iomanip>

#include "client/panels/connectionPanel.h"
#include "client/panels/lobbylistPanel.h"
#include "client/clientApp.h"
#include "client/uiController.h"
#include "client/networkClient.h"
#include "common/message.h"
#include "common/playerInfo.h"
#include "client/panels/lobbyPanel.h"
#include "client/panels/button.h"

using rummikub::common::Message;
using rummikub::common::PlayerInfo;

LobbyPanel::LobbyPanel(UiController& uiController) : Panel(uiController) {
    // Feature: Settings Container
    // Settings container on left side - LARGER to match ConnectionPanel
    settingsContainerRect = sf::FloatRect({50, 250}, {550, 600});

    float fieldWidth = 200.f;  // INCREASED from 400
    float fieldHeight = 80.f;  // INCREASED from 60
    float padding = 40.f;
    float startY = 320.f;
    
    roundsFieldSquare = sf::FloatRect({75, startY}, {fieldWidth, fieldHeight});
    timerFieldSquare = sf::FloatRect({75, startY + fieldHeight + padding}, {fieldWidth, fieldHeight});
    extremeToggleSquare = sf::FloatRect({75, startY + 2 * (fieldHeight + padding)}, {fieldWidth, fieldHeight});

    // Player list container in center
    playerListContainerRect = sf::FloatRect({650, 300}, {700, 600});


    // FEATURE: Back button, restyled with chat
    backButton = std::make_unique<Button>(
        960, 1002,                          // x, y (centered at bottom)
        0, 0,                               // width, height (use scale instead)
        sf::Vector2f(0.32f, 0.32f),         // scale, just like ConnectionPanel
        "title_button.png",                 // texture
        "ui-click.mp3",                     // click sound
        "Back",                             // label
        [&]() { handleBackButtonLogic(); }, // onClick callback
        uiController                        // UiController reference
    );
    // Start button
    startButton = std::make_unique<Button>(
        1650, 650,                          // x, y
        0, 0,                               // width, height (use scale instead)
        sf::Vector2f(0.32f, 0.32f),         // scale, just like ConnectionPanel
        "title_button.png",                 // texture
        "ui-click.mp3",                     // click sound
        "Start",                           // label
        [&]() { handleStartButtonLogic(); }, // onClick callback
        uiController                        // UiController reference
    );
        // NEW: Ready-Up button for HOST only (middle-right)
    readyUpButton = std::make_unique<Button>(
        1650, 870,                           // x, y (right side, middle)
        0, 0,                                // width, height (use scale)
        sf::Vector2f(0.28f, 0.28f),          // scale (slightly smaller)
        "title_button.png",                  // texture
        "ui-click.mp3",                      // click sound
        "Ready Up",                          // label
        [&]() { handleReadyUpButtonLogic(); }, // onClick callback
        uiController                         // UiController reference
    );
        // NEW: Ready button for NON-HOST players (left side, middle)
    readyButton = std::make_unique<Button>(
        1650, 870,                           // x, y (left side, middle)
        0, 0,                                // width, height (use scale)
        sf::Vector2f(0.28f, 0.28f),          // scale (slightly smaller)
        "title_button.png",                  // texture
        "ui-click.mp3",                      // click sound
        "Ready",                             // label
        [&]() { handleReadyButtonLogic(); }, // onClick callback
        uiController                         // UiController reference
    );

        // NEW: Leaderboard button (bottom left corner)
    leaderboardButton = std::make_unique<Button>(
        200, 1040,                           // x, y (bottom left)
        0, 0,                                // width, height (use scale)
        sf::Vector2f(0.24f, 0.24f),          // scale (small button)
        "title_button.png",                  // texture
        "ui-click.mp3",                      // click sound
        "Leaderboard",                       // label
        [&]() { handleLeaderboardButtonLogic(); }, // onClick callback
        uiController                         // UiController reference
    );


}

void LobbyPanel::on_enter() {
    uiController.soundManager.stopAllMusic();
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("newLobbyMusic.mp3"));
    
    lobbyId = uiController.getClientApp()->getLocalLobbyId();

    // Request current player list
    NetworkClient* nc = uiController.getNetworkClient();
    if (nc) {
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

void LobbyPanel::on_exit() {
    readyButtonRects.clear();
}

void LobbyPanel::tick() {
    timeCursor += 1.f / 60.f;
    if (timeCursor > 0.5f) {
        showCursor = !showCursor;
        timeCursor = 0.f;
    }
    if(backButton) {
        backButton->tick();
    }
    if(startButton) {
        startButton->tick();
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

}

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

    // Draw title
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    
    sf::Text title(*font);
    title.setString("Lobby");
    title.setCharacterSize(90);
    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin({titleBounds.position.x + titleBounds.size.x / 2.f,
                     titleBounds.position.y + titleBounds.size.y / 2.f});
    title.setPosition({960, 150});
    title.setFillColor(sf::Color(74, 36, 22));
    title.setOutlineColor(sf::Color(255, 255, 255));
    title.setOutlineThickness(5.f);
    window.draw(title);

    // Draw settings panel
    drawSettingsPanel(window);

    // Draw player list
    drawPlayerList(window);

    // Draw back button
    if(backButton) {
        backButton->draw(window);
    }

    // Draw start button
    if(startButton) {
        startButton->draw(window);
    }

        // NEW: Draw leaderboard button
    if(leaderboardButton) {
        leaderboardButton->draw(window);
    }
    
    // NEW: Draw leaderboard overlay if shown
    if(showLeaderboard) {
        drawLeaderboardOverlay(window);
    }


        // NEW: Draw ready button (only for NON-HOST players)
    if(readyButton && !isHost) {
        readyButton->draw(window);
    }
    
        // NEW: Draw ready status circles in player list
    for (size_t i = 0; i < currentPlayers.size(); ++i) {
        const auto& player = currentPlayers[i];
        if (i < readyButtonRects.size()) {
            // Draw circle next to player name
            float circleX = playerListContainerRect.position.x + playerListContainerRect.size.x - 80.f;
            float circleY = readyButtonRects[i].position.y + readyButtonRects[i].size.y / 2.f;
            
            sf::CircleShape statusCircle(15.f);  // 30px diameter
            statusCircle.setPosition(sf::Vector2f(circleX - 15.f, circleY - 15.f));
            
            // Green if ready, grey if not
            if (player.isReady) {
                statusCircle.setFillColor(sf::Color::Green);
            } else {
                statusCircle.setFillColor(sf::Color(128, 128, 128));  // Grey
            }
            
            window.draw(statusCircle);
        }
    }


}

void LobbyPanel::drawSettingsPanel(sf::RenderWindow& window) {
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));

    // Rounded rectangle helper - EXACTLY like ConnectionPanel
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

    // Draw field helper - EXACTLY like ConnectionPanel
    auto drawField = [&](const sf::FloatRect& rec, const std::string& label, const std::string& value, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float padding = 6.f;

        // Outer rectangle (black outline)
        roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), focused);

        // Middle rectangle (creamy yellow)
        roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}), focused ? sf::Color(255, 209, 63) : sf::Color(254, 189, 59), focused);

        // Inner rectangle (lighter creamy)
        roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, {w - 4 * padding, h - 4 * padding}), focused ? sf::Color(255, 255, 219) : sf::Color(254, 233, 198), focused);

        // Label
        sf::Text lab(*font);
        lab.setString(label);
        lab.setCharacterSize(40);
        lab.setPosition(sf::Vector2f(x, y - 55.f));
        lab.setFillColor(sf::Color::Black);
        lab.setOutlineColor(sf::Color::White);
        lab.setOutlineThickness(5.f);
        window.draw(lab);

        // Input text
        std::string display = value;
        if (focused && showCursor) display.push_back('|');

        sf::Text txt(*font);
        txt.setString(display);
        txt.setCharacterSize(32);
        txt.setPosition(sf::Vector2f(x + 24.f, y + 12.f));
        txt.setFillColor(sf::Color::Black);
        window.draw(txt);
    };

    // Draw container background
    roundedRectangle(settingsContainerRect, sf::Color(200, 170, 120), false);

    // Draw container label
    sf::Text containerLabel(*font);
    containerLabel.setString("Settings");
    containerLabel.setCharacterSize(40);
    containerLabel.setPosition(sf::Vector2f(settingsContainerRect.position.x + 15, 
                                          settingsContainerRect.position.y - 60));
    containerLabel.setFillColor(sf::Color::Black);
    containerLabel.setOutlineColor(sf::Color::White);
    containerLabel.setOutlineThickness(5.f);
    window.draw(containerLabel);

    // Draw input fields
    drawField(roundsFieldSquare, "# of Rounds", std::to_string(settingsRounds), focusedSettingField == 0);
    drawField(timerFieldSquare, "Timer Length", std::to_string(settingsTimerLength), focusedSettingField == 1);
    
    // Extreme mode toggle field
    {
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
        lab.setCharacterSize(40);
        lab.setPosition(sf::Vector2f(x, y - 55.f));
        lab.setFillColor(sf::Color::Black);
        lab.setOutlineColor(sf::Color::White);
        lab.setOutlineThickness(5.f);
        window.draw(lab);

        std::string toggleText = settingsExtremeMode ? "ON" : "OFF";
        sf::Color toggleColor = settingsExtremeMode ? sf::Color::Green : sf::Color::Red;

        sf::Text txt(*font);
        txt.setString(toggleText);
        txt.setCharacterSize(32);
        txt.setPosition(sf::Vector2f(x + 24.f, y + 12.f));
        txt.setFillColor(toggleColor);
        window.draw(txt);
    }
}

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
    listTitle.setCharacterSize(36);
    listTitle.setPosition(sf::Vector2f(playerListContainerRect.position.x + 20, 
                                      playerListContainerRect.position.y - 60));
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
        itemBg.setFillColor(sf::Color(240, 220, 180));
        itemBg.setOutlineColor(sf::Color::Black);
        itemBg.setOutlineThickness(2.f);
        window.draw(itemBg);

        // Player name
        sf::Text playerName(*font);
        playerName.setString(player.name);
        playerName.setCharacterSize(24);
        playerName.setPosition(sf::Vector2f(itemRect.position.x + 15, itemRect.position.y + 22));
        playerName.setFillColor(sf::Color::Black);
        window.draw(playerName);

        // Host indicator (violet badge)
        if (player.id == hostId) {
            sf::CircleShape hostBadge(12.f);
            hostBadge.setFillColor(sf::Color(200, 100, 255));
            hostBadge.setOutlineColor(sf::Color::Black);
            hostBadge.setOutlineThickness(1.f);
            hostBadge.setPosition(sf::Vector2f(itemRect.position.x + 200, 
                                             itemRect.position.y + 24));
            window.draw(hostBadge);

            sf::Text hostLabel(*font);
            hostLabel.setString("H");
            hostLabel.setCharacterSize(18);
            hostLabel.setFillColor(sf::Color::White);
            sf::FloatRect hostLabelBounds = hostLabel.getLocalBounds();
            hostLabel.setOrigin({hostLabelBounds.position.x + hostLabelBounds.size.x / 2.f,
                               hostLabelBounds.position.y + hostLabelBounds.size.y / 2.f});
            hostLabel.setPosition(sf::Vector2f(itemRect.position.x + 212,
                                             itemRect.position.y + 36));
            window.draw(hostLabel);
        }

        // Ready status indicator
        float readyIndicatorX = itemRect.position.x + itemRect.size.x - 80;
        sf::CircleShape readyIndicator(10.f);
        
        bool isReady = playerReadyStatus.count(player.id) > 0 && playerReadyStatus.at(player.id);
        readyIndicator.setFillColor(isReady ? sf::Color::Green : sf::Color(150, 150, 150));
        readyIndicator.setOutlineColor(sf::Color::Black);
        readyIndicator.setOutlineThickness(1.f);
        readyIndicator.setPosition(sf::Vector2f(readyIndicatorX, itemRect.position.y + 28));
        window.draw(readyIndicator);

        // Ready button for non-host players
        if (!isHost && player.id == localPlayerId) {
            sf::FloatRect readyButtonRect({itemRect.position.x + itemRect.size.x - 50, 
                                          itemRect.position.y + 15},
                                         {40, 40});
            readyButtonRects.push_back(readyButtonRect);

            sf::RectangleShape readyButton(readyButtonRect.size);
            readyButton.setPosition(readyButtonRect.position);
            readyButton.setFillColor(isReady ? sf::Color(100, 200, 100) : sf::Color(200, 100, 100));
            readyButton.setOutlineColor(sf::Color::Black);
            readyButton.setOutlineThickness(2.f);
            window.draw(readyButton);

            sf::Text readyText(*font);
            readyText.setString(isReady ? "✓" : "✗");
            readyText.setCharacterSize(20);
            readyText.setFillColor(sf::Color::White);
            sf::FloatRect readyTextBounds = readyText.getLocalBounds();
            readyText.setOrigin({readyTextBounds.position.x + readyTextBounds.size.x / 2.f,
                               readyTextBounds.position.y + readyTextBounds.size.y / 2.f});
            readyText.setPosition(sf::Vector2f(readyButtonRect.position.x + readyButtonRect.size.x / 2,
                                             readyButtonRect.position.y + readyButtonRect.size.y / 2));
            window.draw(readyText);
        }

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

void LobbyPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    
    if (backButton) {
        backButton->handle_event(event, window);
    }

    if (startButton) {
        startButton->handle_event(event, window);
    }

    if (readyUpButton && isHost) {
        readyUpButton->handle_event(event, window);
    }

    if (readyButton && !isHost) {
        readyButton->handle_event(event, window);
    }

        // NEW: Forward events to leaderboard button
    if (leaderboardButton) {
        leaderboardButton->handle_event(event, window);
    }
    
    // NEW: Handle closing leaderboard on overlay click
        // Close leaderboard with Escape
        // Close leaderboard with Escape
    if (showLeaderboard && event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->scancode == sf::Keyboard::Scan::Escape) {
                showLeaderboard = false;
                std::cout << "LobbyPanel: leaderboard hidden via Escape" << std::endl;
                return; // optional
            }
        }
    }



    
    // COPY-PASTED EVENT HANDLING FROM CONNECTIONPANEL - THIS IS THE EXACT PATTERN THAT WORKS
    // if (event.is<sf::Event::MouseButtonPressed>()) {
    //     sf::View view = window.getView();
    //     sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
    //     sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, view);
    //     //sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
    //     //sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);

    //     // Only host can edit settings
    //     if (true) {
    //         if (roundsFieldSquare.contains(worldPos)) {
    //             focusedSettingField = 0;
    //         } else if (timerFieldSquare.contains(worldPos)) {
    //             focusedSettingField = 1;
    //         } else if (extremeToggleSquare.contains(worldPos)) {
    //             focusedSettingField = 2;
    //         } else {
    //             focusedSettingField = -1;
    //         }
    //     }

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
                            }
                        }
                        break;
                    case 1:
                        if (unicode >= 48 && unicode <= 57) {  // Only digits
                            if (std::to_string(settingsTimerLength).length() < 3) {
                                settingsTimerLength = settingsTimerLength * 10 + (unicode - 48);
                                if (settingsTimerLength > 999) settingsTimerLength = 999;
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
                        if (settingsRounds > 0) settingsRounds = settingsRounds / 10;
                        break;
                    case 1:
                        if (settingsTimerLength > 0) settingsTimerLength = settingsTimerLength / 10;
                        break;
                    case 2:
                        break;
                }
            }
            // Toggle extreme mode with Enter
            else if (key->code == sf::Keyboard::Key::Enter && focusedSettingField == 2 && isHost) {
                settingsExtremeMode = !settingsExtremeMode;
                sendSettingsUpdate();
            }
        }
    }
}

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

void LobbyPanel::handleReadyUpButtonLogic() {
    if (!isHost) return;  // Only host can send ready-up signal
    
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc) return;
    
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

void LobbyPanel::handleReadyButtonLogic() {
    if (isHost) return;  // Only non-host players can use this
    
    // Toggle ready status
    isLocalPlayerReady = !isLocalPlayerReady;
    
    // Send ready status to server
    sendReadyStatusUpdate(isLocalPlayerReady);
}


void LobbyPanel::onReadyUpBroadcast() {
    // Host sent a "Ready Up!" signal to all players
    std::cout << "LobbyPanel: Host says READY UP!" << std::endl;
    
    // Show notification to player
    uiController.setNotificationColor(sf::Color::Green);
    uiController.displayNotification("Host says: Ready Up!");
    
    // Optional: Play a sound effect
    // uiController.soundManager.play(uiController.soundManager.getIdFromFilename("readyup.mp3"));
}

void LobbyPanel::handleLeaderboardButtonLogic() {
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc) return;

    // First time: request from server
    if (leaderboardData.empty()) {
        Message msg;
        msg.type = rummikub::common::MessageType::GETLEADERBOARD;
        msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();

        try {
            nc->sendMessage(msg);
            std::cout << "LobbyPanel: requested leaderboard" << std::endl;
        } catch (const std::exception& e) {
            std::cout << "LobbyPanel: failed to request leaderboard: " << e.what() << std::endl;
        }
    } else {
        // Later presses: just toggle visibility
        showLeaderboard = !showLeaderboard;
        std::cout << "LobbyPanel: leaderboard " << (showLeaderboard ? "shown" : "hidden") << std::endl;
    }
}


void LobbyPanel::onLeaderboardBroadcast(const std::vector<LeaderboardEntry>& entries) {
    leaderboardData = entries;
    showLeaderboard = true;
    
    std::cout << "LobbyPanel: received leaderboard with " << entries.size() << " players" << std::endl;
    for (const auto& entry : entries) {
        std::cout << "  - " << entry.playerName << ": " << entry.totalScore << " points" << std::endl;
    }
}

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
                              ? sf::Color(150, 220, 255)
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
    closeText.setString("Press Esc or click the Leaderboard button again to close");
    closeText.setCharacterSize(18);
    closeText.setFillColor(sf::Color(180, 180, 180));
    closeText.setOutlineColor(sf::Color::Black);
    closeText.setOutlineThickness(2.f);
    closeText.setPosition(sf::Vector2f(tableX + leftPadding, tableY + tableHeight - 40.f));
    window.draw(closeText);
}







void LobbyPanel::sendSettingsUpdate() {
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc) return;

    Message msg;
    msg.type = rummikub::common::MessageType::UPDATESETTINGS;
    msg.payload = {
        {"rounds", settingsRounds},
        {"timerLength", settingsTimerLength},
        {"extremeMode", settingsExtremeMode}
    };

    try {
        nc->sendMessage(msg);
        std::cout << "LobbyPanel: sent settings update" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send settings: " << e.what() << std::endl;
    }
}

void LobbyPanel::sendReadyStatusUpdate(bool isReady) {
    NetworkClient* nc = uiController.getNetworkClient();
    if (!nc) return;
    
    Message msg;
    msg.type = rummikub::common::MessageType::READYSTATUS;
    msg.payload = {
        {"isReady", isReady},
        {"lobbyId", lobbyId}
    };
    
    try {
        nc->sendMessage(msg);
        std::cout << "LobbyPanel: sent ready status: " << (isReady ? "READY" : "NOT_READY") << " for lobby " << lobbyId << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send ready status: " << e.what() << std::endl;
    }
}




void LobbyPanel::onPlayerListUpdate(const std::vector<PlayerInfo>& players, int newHostId) {
    
    ClientApp* app = uiController.getClientApp();
    if (app) {
        localPlayerName = app->getLocalName();
        localPlayerId = app->getLocalId();
        lobbyId = app->getLocalLobbyId();
        //lobbyName = app->get
        
        std::cout << "LobbyPanel::on_enter() - localPlayerId=" << localPlayerId 
                  << ", localPlayerName=" << localPlayerName << std::endl;
    }
    
    hostId = newHostId;
    isHost = (localPlayerId == hostId);
    
    currentPlayers = players;
    std::sort(currentPlayers.begin(), currentPlayers.end(), 
        [this](const PlayerInfo& a, const PlayerInfo& b) {
            if (a.id == hostId) return true;
            if (b.id == hostId) return false;
            return a.id < b.id;
        });

    std::cout << "LobbyPanel::onPlayerListUpdate() - hostId=" << hostId 
              << ", I am " << (isHost ? "HOST" : "PLAYER") << std::endl;
}

void LobbyPanel::onSettingsUpdate(int rounds, int timerLength, bool extremeMode) {
    settingsRounds = rounds;
    settingsTimerLength = timerLength;
    settingsExtremeMode = extremeMode;
    numRounds = rounds; // Update for leaderboard display
}

void LobbyPanel::onReadyStatusUpdate(const std::map<int, bool>& readyStatus) {
    playerReadyStatus = readyStatus;
    
    std::cout << "LobbyPanel::onReadyStatusUpdate() - updating " << readyStatus.size() << " players" << std::endl;
    
    // Update the current players' ready states
    for (auto& player : currentPlayers) {
        auto it = readyStatus.find(player.id);
        if (it != readyStatus.end()) {
            player.isReady = it->second;
            std::cout << "LobbyPanel: updated player " << player.id << " (" << player.name << ") ready=" << it->second << std::endl;
        }
    }
}


