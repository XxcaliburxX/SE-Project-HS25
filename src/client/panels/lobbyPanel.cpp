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

using rummikub::common::Message;
using rummikub::common::PlayerInfo;

LobbyPanel::LobbyPanel(UiController& uiController) : Panel(uiController) {
    // Settings container on left side
    settingsContainerRect = sf::FloatRect({50, 300}, {450, 500});
    
    float fieldWidth = 400.f;
    float fieldHeight = 60.f;
    float padding = 40.f;
    float startY = 350.f;
    
    roundsFieldSquare = sf::FloatRect({75, startY}, {fieldWidth, fieldHeight});
    timerFieldSquare = sf::FloatRect({75, startY + fieldHeight + padding}, {fieldWidth, fieldHeight});
    extremeToggleSquare = sf::FloatRect({75, startY + 2 * (fieldHeight + padding)}, {fieldWidth, fieldHeight});

    // Player list container in center
    playerListContainerRect = sf::FloatRect({600, 300}, {700, 600});
}

void LobbyPanel::on_enter() {
    uiController.soundManager.stopAllMusic();
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("newLobbyMusic.mp3"));

    ClientApp* app = uiController.getClientApp();
    if (app) {
        localPlayerName = app->getLocalName();
        localPlayerId = app->getLocalId();
        lobbyId = app->getLocalLobbyId();
        
        std::cout << "LobbyPanel::on_enter() - localPlayerId=" << localPlayerId 
                  << ", localPlayerName=" << localPlayerName 
                  << ", lobbyId=" << lobbyId << std::endl;
    }

    // Request current player list from server
    NetworkClient* nc = uiController.getNetworkClient();
    if (nc) {
        Message msg;
        msg.type = rummikub::common::MessageType::GETPLAYERSREQUEST;
        msg.payload = nlohmann::json::object();
        try {
            nc->sendMessage(msg);
            std::cout << "LobbyPanel: sent GETPLAYERSREQUEST" << std::endl;
        } catch (const std::exception& e) {
            std::cout << "LobbyPanel: failed to request players: " << e.what() << std::endl;
        }
    }

    std::cout << "LobbyPanel: entered with lobbyId=" << lobbyId << ", playerId=" << localPlayerId << std::endl;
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

    // Draw settings panel (Feature 1)
    drawSettingsPanel(window);

    // Draw player list (Features 2 & 3)
    drawPlayerList(window);
}

void LobbyPanel::drawSettingsPanel(sf::RenderWindow& window) {
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));

    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;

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

    auto drawField = [&](const sf::FloatRect& rec, const std::string& label, 
                        const std::string& value, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float padding = 6.f;

        bool canEdit = isHost;

        roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), focused && canEdit);
        roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}),
                        focused && canEdit ? sf::Color(255, 209, 63) : sf::Color(254, 189, 59), 
                        focused && canEdit);
        roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, 
                        {w - 4 * padding, h - 4 * padding}),
                        focused && canEdit ? sf::Color(255, 255, 219) : sf::Color(254, 233, 198), 
                        focused && canEdit);

        sf::Text lab(*font);
        lab.setString(label);
        lab.setCharacterSize(26);
        lab.setPosition(sf::Vector2f(x, y - 45.f));
        lab.setFillColor(sf::Color::Black);
        lab.setOutlineColor(sf::Color::White);
        lab.setOutlineThickness(2.f);
        window.draw(lab);

        std::string display = value;
        if (focused && canEdit && showCursor) {
            display.push_back('|');
        }

        sf::Text txt(*font);
        txt.setString(display);
        txt.setCharacterSize(20);
        txt.setPosition(sf::Vector2f(x + 20.f, y + 18.f));
        txt.setFillColor(sf::Color::Black);
        window.draw(txt);

        if (!canEdit) {
            sf::Text hostOnly(*font);
            hostOnly.setString("(Host)");
            hostOnly.setCharacterSize(12);
            hostOnly.setPosition(sf::Vector2f(x + w + 5.f, y + 22.f));
            hostOnly.setFillColor(sf::Color::Red);
            window.draw(hostOnly);
        }
    };

    roundedRectangle(settingsContainerRect, sf::Color(200, 170, 120), false);

    sf::Text containerLabel(*font);
    containerLabel.setString("Settings");
    containerLabel.setCharacterSize(32);
    containerLabel.setPosition(sf::Vector2f(settingsContainerRect.position.x + 15, 
                                          settingsContainerRect.position.y - 55));
    containerLabel.setFillColor(sf::Color::Black);
    containerLabel.setOutlineColor(sf::Color::White);
    containerLabel.setOutlineThickness(2.f);
    window.draw(containerLabel);

    drawField(roundsFieldSquare, "Rounds", std::to_string(settingsRounds), 
             focusedSettingField == 0);
    drawField(timerFieldSquare, "Timer", std::to_string(settingsTimerLength), 
             focusedSettingField == 1);
    
    // Extreme mode toggle
    {
        sf::Vector2f position = extremeToggleSquare.position;
        sf::Vector2f size = extremeToggleSquare.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float padding = 6.f;
        bool canEdit = isHost;
        bool focused = focusedSettingField == 2;

        roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), focused && canEdit);
        roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}),
                        focused && canEdit ? sf::Color(255, 209, 63) : sf::Color(254, 189, 59), 
                        focused && canEdit);
        roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, 
                        {w - 4 * padding, h - 4 * padding}),
                        focused && canEdit ? sf::Color(255, 255, 219) : sf::Color(254, 233, 198), 
                        focused && canEdit);

        sf::Text lab(*font);
        lab.setString("Extreme");
        lab.setCharacterSize(26);
        lab.setPosition(sf::Vector2f(x, y - 45.f));
        lab.setFillColor(sf::Color::Black);
        lab.setOutlineColor(sf::Color::White);
        lab.setOutlineThickness(2.f);
        window.draw(lab);

        std::string toggleText = settingsExtremeMode ? "ON" : "OFF";
        sf::Color toggleColor = settingsExtremeMode ? sf::Color::Green : sf::Color::Red;

        sf::Text txt(*font);
        txt.setString(toggleText);
        txt.setCharacterSize(20);
        txt.setPosition(sf::Vector2f(x + 20.f, y + 18.f));
        txt.setFillColor(toggleColor);
        window.draw(txt);

        if (!canEdit) {
            sf::Text hostOnly(*font);
            hostOnly.setString("(Host)");
            hostOnly.setCharacterSize(12);
            hostOnly.setPosition(sf::Vector2f(x + w + 5.f, y + 22.f));
            hostOnly.setFillColor(sf::Color::Red);
            window.draw(hostOnly);
        }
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
    listTitle.setCharacterSize(32);
    listTitle.setPosition(sf::Vector2f(playerListContainerRect.position.x + 20, 
                                      playerListContainerRect.position.y - 55));
    listTitle.setFillColor(sf::Color::Black);
    listTitle.setOutlineColor(sf::Color::White);
    listTitle.setOutlineThickness(2.f);
    window.draw(listTitle);

    readyButtonRects.clear();

    // Draw each player
    float currentY = playerListContainerRect.position.y + 30.f;
    int playerIndex = 0;

    for (const auto& player : currentPlayers) {
        if (playerIndex >= 6) break;  // Max 6 players visible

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
        playerName.setCharacterSize(22);
        playerName.setPosition(sf::Vector2f(itemRect.position.x + 15, itemRect.position.y + 22));
        playerName.setFillColor(sf::Color::Black);
        window.draw(playerName);

        // Host indicator (violet badge with "H")
        if (player.id == hostId) {
            sf::CircleShape hostBadge(12.f);
            hostBadge.setFillColor(sf::Color(200, 100, 255));  // Violet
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

        // Ready status indicator (Feature 3) - Green circle if ready, grey if not
        float readyIndicatorX = itemRect.position.x + itemRect.size.x - 80;
        sf::CircleShape readyIndicator(10.f);
        
        bool isReady = playerReadyStatus.count(player.id) > 0 && playerReadyStatus.at(player.id);
        readyIndicator.setFillColor(isReady ? sf::Color::Green : sf::Color(150, 150, 150));
        readyIndicator.setOutlineColor(sf::Color::Black);
        readyIndicator.setOutlineThickness(1.f);
        readyIndicator.setPosition(sf::Vector2f(readyIndicatorX, itemRect.position.y + 28));
        window.draw(readyIndicator);

        // Ready button for non-host players (Feature 3)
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

    // Display message if no players
    if (currentPlayers.empty()) {
        sf::Text noPlayers(*font);
        noPlayers.setString("Waiting for players...");
        noPlayers.setCharacterSize(20);
        noPlayers.setPosition(sf::Vector2f(playerListContainerRect.position.x + 50,
                                         playerListContainerRect.position.y + 150));
        noPlayers.setFillColor(sf::Color::Red);
        window.draw(noPlayers);
    }
}

void LobbyPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    handleSettingsInput(event, window);
    handlePlayerListInteraction(event, window);
}

void LobbyPanel::handleSettingsInput(const sf::Event& event, sf::RenderWindow& window) {
    if (!isHost) return;

    if (event.is<sf::Event::MouseButtonPressed>()) {
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);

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

    if (event.is<sf::Event::TextEntered>() && focusedSettingField != -1 && focusedSettingField != 2) {
        if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            uint32_t unicode = entered->unicode;

            if (unicode >= 48 && unicode <= 57) {
                if (focusedSettingField == 0 && settingsRounds < 99) {
                    settingsRounds = settingsRounds * 10 + (unicode - 48);
                    if (settingsRounds > 99) settingsRounds = 99;
                } else if (focusedSettingField == 1 && settingsTimerLength < 999) {
                    settingsTimerLength = settingsTimerLength * 10 + (unicode - 48);
                    if (settingsTimerLength > 999) settingsTimerLength = 999;
                }
            }
        }
    }

    if (event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Backspace && focusedSettingField != -1) {
                if (focusedSettingField == 0) {
                    settingsRounds = settingsRounds / 10;
                } else if (focusedSettingField == 1) {
                    settingsTimerLength = settingsTimerLength / 10;
                }
            } else if (key->code == sf::Keyboard::Key::Enter && focusedSettingField == 2) {
                settingsExtremeMode = !settingsExtremeMode;
                sendSettingsUpdate();
            } else if (key->code == sf::Keyboard::Key::Enter && (focusedSettingField == 0 || focusedSettingField == 1)) {
                sendSettingsUpdate();
                focusedSettingField = -1;
            }
        }
    }
}

void LobbyPanel::handlePlayerListInteraction(const sf::Event& event, sf::RenderWindow& window) {
    if (isHost) return;  // Only non-host players have ready buttons

    if (event.is<sf::Event::MouseButtonPressed>()) {
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);

        for (size_t i = 0; i < readyButtonRects.size(); ++i) {
            if (readyButtonRects[i].contains(worldPos)) {
                bool currentReady = playerReadyStatus.count(localPlayerId) > 0 && 
                                   playerReadyStatus[localPlayerId];
                sendReadyStatusUpdate(!currentReady);
                std::cout << "LobbyPanel: clicked ready button, toggling to " 
                          << (!currentReady) << std::endl;
                break;
            }
        }
    }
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
        std::cout << "LobbyPanel: sent settings update - rounds=" << settingsRounds 
                  << ", timer=" << settingsTimerLength << ", extreme=" << settingsExtremeMode << std::endl;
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
        {"isReady", isReady}
    };

    try {
        nc->sendMessage(msg);
        std::cout << "LobbyPanel: sent ready status: " << (isReady ? "READY" : "NOT_READY") << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send ready status: " << e.what() << std::endl;
    }
}

void LobbyPanel::onPlayerListUpdate(const std::vector<PlayerInfo>& players, int newHostId) {
    hostId = newHostId;
    isHost = (localPlayerId == hostId);
    
    // Sort players: host first, then others by ID
    currentPlayers = players;
    std::sort(currentPlayers.begin(), currentPlayers.end(), 
        [this](const PlayerInfo& a, const PlayerInfo& b) {
            if (a.id == hostId) return true;
            if (b.id == hostId) return false;
            return a.id < b.id;
        });

    std::cout << "LobbyPanel::onPlayerListUpdate() - hostId=" << hostId 
              << ", I am " << (isHost ? "HOST" : "PLAYER") 
              << ", players count=" << players.size() << std::endl;
    
    for (const auto& p : currentPlayers) {
        std::cout << "  - Player: id=" << p.id << ", name=" << p.name 
                  << ", isHost=" << p.isHost << ", isReady=" << p.isReady << std::endl;
    }
}

void LobbyPanel::onSettingsUpdate(int rounds, int timerLength, bool extremeMode) {
    settingsRounds = rounds;
    settingsTimerLength = timerLength;
    settingsExtremeMode = extremeMode;
    std::cout << "LobbyPanel::onSettingsUpdate() - rounds=" << rounds 
              << ", timer=" << timerLength << ", extreme=" << extremeMode << std::endl;
}

void LobbyPanel::onReadyStatusUpdate(const std::map<int, bool>& readyStatus) {
    playerReadyStatus = readyStatus;
    
    std::cout << "LobbyPanel::onReadyStatusUpdate() - ";
    for (const auto& [playerId, ready] : playerReadyStatus) {
        std::cout << "player" << playerId << "=" << (ready ? "READY" : "NOT_READY") << " ";
    }
    std::cout << std::endl;
}
