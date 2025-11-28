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
#include "client/panels/lobbyPanel.h"

using rummikub::common::Message;

LobbyPanel::LobbyPanel(UiController& uiController) : Panel(uiController) {
    // Initialize settings container on left side, vertically centered
    settingsContainerRect = sf::FloatRect({200, 300}, {500, 500});
    
    // Three input fields within container
    float fieldWidth = 450.f;
    float fieldHeight = 60.f;
    float padding = 40.f;
    float startY = 350.f;
    
    roundsFieldSquare = sf::FloatRect({225, startY}, {fieldWidth, fieldHeight});
    timerFieldSquare = sf::FloatRect({225, startY + fieldHeight + padding}, {fieldWidth, fieldHeight});
    extremeToggleSquare = sf::FloatRect({225, startY + 2 * (fieldHeight + padding)}, {fieldWidth, fieldHeight});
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
    }

    // Request current player list to get host info
    NetworkClient* nc = uiController.getNetworkClient();
    if (nc) {
        Message msg;
        msg.type = rummikub::common::MessageType::GETPLAYERSREQUEST;
        msg.payload = nlohmann::json::object();
        try {
            nc->sendMessage(msg);
        } catch (const std::exception& e) {
            std::cout << "LobbyPanel: failed to request players: " << e.what() << std::endl;
        }
    }
    //debugging
    std::cout << "LobbyPanel: entered with lobbyId=" << lobbyId << ", playerId=" << localPlayerId << "called" << localPlayerName <<std::endl;
}

void LobbyPanel::on_exit() {}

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

    // Draw settings panel
    drawSettingsPanel(window);
}

void LobbyPanel::drawSettingsPanel(sf::RenderWindow& window) {
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));

    // Helper lambda to draw rounded rectangles (same as ConnectionPanel)
    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;

        // Draw filled corners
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

        // Fill sides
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

    // Helper lambda to draw input fields
    auto drawField = [&](const sf::FloatRect& rec, const std::string& label, 
                        const std::string& value, bool focused, int fieldIndex) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;
        float padding = 6.f;

        // Only allow editing if player is host
        bool canEdit = isHost;

        // Outer rectangle (dark brown)
        roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), focused && canEdit);

        // Middle rectangle (creamy yellow)
        roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}),
                        focused && canEdit ? sf::Color(255, 209, 63) : sf::Color(254, 189, 59), 
                        focused && canEdit);

        // Inner rectangle (lighter creamy)
        roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, 
                        {w - 4 * padding, h - 4 * padding}),
                        focused && canEdit ? sf::Color(255, 255, 219) : sf::Color(254, 233, 198), 
                        focused && canEdit);

        // Label
        sf::Text lab(*font);
        lab.setString(label);
        lab.setCharacterSize(32);
        lab.setPosition(sf::Vector2f(x, y - 50.f));
        lab.setFillColor(sf::Color::Black);
        lab.setOutlineColor(sf::Color::White);
        lab.setOutlineThickness(3.f);
        window.draw(lab);

        // Input text
        std::string display = value;
        if (focused && canEdit && showCursor) {
            display.push_back('|');
        }

        sf::Text txt(*font);
        txt.setString(display);
        txt.setCharacterSize(24);
        txt.setPosition(sf::Vector2f(x + 24.f, y + 15.f));
        txt.setFillColor(sf::Color::Black);
        window.draw(txt);

        // Display "Host only" message if not host
        if (!canEdit) {
            sf::Text hostOnly(*font);
            hostOnly.setString("(Host only)");
            hostOnly.setCharacterSize(16);
            hostOnly.setPosition(sf::Vector2f(x + w + 10.f, y + 20.f));
            hostOnly.setFillColor(sf::Color::Red);
            window.draw(hostOnly);
        }
    };

    // Draw settings container background
    roundedRectangle(settingsContainerRect, sf::Color(200, 170, 120), false);

    // Draw container label
    sf::Text containerLabel(*font);
    containerLabel.setString("Lobby Settings");
    containerLabel.setCharacterSize(40);
    containerLabel.setPosition(sf::Vector2f(settingsContainerRect.position.x + 20, 
                                          settingsContainerRect.position.y - 60));
    containerLabel.setFillColor(sf::Color::Black);
    containerLabel.setOutlineColor(sf::Color::White);
    containerLabel.setOutlineThickness(3.f);
    window.draw(containerLabel);

    // Draw input fields
    drawField(roundsFieldSquare, "# of Rounds", std::to_string(settingsRounds), 
             focusedSettingField == 0, 0);
    drawField(timerFieldSquare, "Timer Length (s)", std::to_string(settingsTimerLength), 
             focusedSettingField == 1, 1);
    
    // For extreme mode toggle, draw differently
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

        // Draw rounded rectangles for toggle
        roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), focused && canEdit);
        roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}),
                        focused && canEdit ? sf::Color(255, 209, 63) : sf::Color(254, 189, 59), 
                        focused && canEdit);
        roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, 
                        {w - 4 * padding, h - 4 * padding}),
                        focused && canEdit ? sf::Color(255, 255, 219) : sf::Color(254, 233, 198), 
                        focused && canEdit);

        // Label
        sf::Text lab(*font);
        lab.setString("Extreme Mode");
        lab.setCharacterSize(32);
        lab.setPosition(sf::Vector2f(x, y - 50.f));
        lab.setFillColor(sf::Color::Black);
        lab.setOutlineColor(sf::Color::White);
        lab.setOutlineThickness(3.f);
        window.draw(lab);

        // Toggle display
        std::string toggleText = settingsExtremeMode ? "ON" : "OFF";
        sf::Color toggleColor = settingsExtremeMode ? sf::Color::Green : sf::Color::Red;

        sf::Text txt(*font);
        txt.setString(toggleText);
        txt.setCharacterSize(24);
        txt.setPosition(sf::Vector2f(x + 24.f, y + 15.f));
        txt.setFillColor(toggleColor);
        window.draw(txt);

        // Display "Host only" message if not host
        if (!canEdit) {
            sf::Text hostOnly(*font);
            hostOnly.setString("(Host only)");
            hostOnly.setCharacterSize(16);
            hostOnly.setPosition(sf::Vector2f(x + w + 10.f, y + 20.f));
            hostOnly.setFillColor(sf::Color::Red);
            window.draw(hostOnly);
        }
    }
}

void LobbyPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    handleSettingsInput(event, window);
}

void LobbyPanel::handleSettingsInput(const sf::Event& event, sf::RenderWindow& window) {
    // Only host can edit settings
    if (!isHost) return;

    if (event.is<sf::Event::MouseButtonPressed>()) {
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);

        // Determine which field is focused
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

    // Handle text input for rounds and timer
    if (event.is<sf::Event::TextEntered>() && focusedSettingField != -1 && focusedSettingField != 2) {
        if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            uint32_t unicode = entered->unicode;

            // Only allow digits
            if (unicode >= 48 && unicode <= 57) { // 0-9
                if (focusedSettingField == 0) {
                    if (std::to_string(settingsRounds).length() < 2) {
                        settingsRounds = settingsRounds * 10 + (unicode - 48);
                        if (settingsRounds > 99) settingsRounds = 99;
                    }
                } else if (focusedSettingField == 1) {
                    if (std::to_string(settingsTimerLength).length() < 3) {
                        settingsTimerLength = settingsTimerLength * 10 + (unicode - 48);
                        if (settingsTimerLength > 999) settingsTimerLength = 999;
                    }
                }
            }
        }
    }

    // Handle backspace
    if (event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Backspace && focusedSettingField != -1) {
                if (focusedSettingField == 0) {
                    settingsRounds = settingsRounds / 10;
                } else if (focusedSettingField == 1) {
                    settingsTimerLength = settingsTimerLength / 10;
                }
            }
            // Toggle extreme mode with Enter key when focused on toggle
            else if (key->code == sf::Keyboard::Key::Enter && focusedSettingField == 2) {
                settingsExtremeMode = !settingsExtremeMode;
                sendSettingsUpdate();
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
        std::cout << "LobbyPanel: sent settings update" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "LobbyPanel: failed to send settings: " << e.what() << std::endl;
    }
}

void LobbyPanel::onPlayerListUpdate(const std::vector<rummikub::common::PlayerInfo>& players, 
                                   int newHostId) {
    hostId = newHostId;
    isHost = (localPlayerId == hostId);
    std::cout << "LobbyPanel: host is " << hostId << ", I am " << (isHost ? "HOST" : "PLAYER") << std::endl;
}

void LobbyPanel::onSettingsUpdate(int rounds, int timerLength, bool extremeMode) {
    settingsRounds = rounds;
    settingsTimerLength = timerLength;
    settingsExtremeMode = extremeMode;
    std::cout << "LobbyPanel: settings updated - rounds=" << rounds << ", timer=" << timerLength 
              << ", extreme=" << extremeMode << std::endl;
}

void LobbyPanel::onReadyStatusUpdate(const std::vector<std::pair<int, bool>>& playerReadyStatus) {
    // Feature 3 --- will implement it later
}
