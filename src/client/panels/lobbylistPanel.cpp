#include<iostream>
#include <sstream>
#include <cstdlib>
#include "client/panels/lobbylistPanel.h"
#include <algorithm>
#include <vector>
#include <string>

#include <sys/stat.h>

#include "client/panels/lobbyInfo.h"
#include "client/uiController.h"
#include "client/networkClient.h"
#include "common/message.h"
#include "client/clientApp.h"

using rummikub::common::Message;

/**
* @file lobbylistPanel.cpp
* @brief Implementation file for the LobbylistPanel class
*/

/**
* @class LobbylistPanel
* @brief Represents the lobby list panel in the UI
*/
LobbylistPanel::LobbylistPanel(UiController& uiController) : Panel(uiController) {

    refreshButton = std::make_unique<Button>(1750, 1015, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "pen-click.mp3", "Refresh", [&]() {
        refresh();
    }, uiController);

    connectButton0 = std::make_unique<Button>(530, 500, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "pen-click.mp3", "Connect", [&]() {
            selectLobby(lobbies[0].id);
            lobbyPasswordField = lobbyPasswordField0;
            if (!isConnecting) joinLobby();
    }, uiController);

    connectButton1 = std::make_unique<Button>(1390, 500, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "pen-click.mp3", "Connect", [&]() {
            selectLobby(lobbies[1].id);
            lobbyPasswordField = lobbyPasswordField1;
            if (!isConnecting) joinLobby();
    }, uiController);

    connectButton2 = std::make_unique<Button>(530, 880, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "pen-click.mp3", "Connect", [&]() {
            selectLobby(lobbies[2].id);
            lobbyPasswordField = lobbyPasswordField2;
            if (!isConnecting) joinLobby();
    }, uiController);

    connectButton3 = std::make_unique<Button>(1390, 880, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "pen-click.mp3", "Connect", [&]() {
            selectLobby(lobbies[3].id);
            lobbyPasswordField = lobbyPasswordField3;
            if (!isConnecting) joinLobby();  
    }, uiController);

    returnButton = std::make_unique<Button>(150, 1015, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "ui-click.mp3", "Back", [&]() {
        uiController.switchToPanel("connection");
    }, uiController);  

    lobbyPasswordFieldSquare0 = sf::FloatRect({380, 360}, {300, 50});
    lobbyPasswordFieldSquare1 = sf::FloatRect({1240, 360}, {300, 50});
    lobbyPasswordFieldSquare2 = sf::FloatRect({380, 740}, {300, 50});
    lobbyPasswordFieldSquare3 = sf::FloatRect({1240, 740}, {300, 50});

    lobbySquare0 = sf::FloatRect({120, 210}, {820, 350});
    lobbySquare1 = sf::FloatRect({980, 210}, {820, 350});
    lobbySquare2 = sf::FloatRect({120, 590}, {820, 350});
    lobbySquare3 = sf::FloatRect({980, 590}, {820, 350});

    focusField = -1;

}

/// @brief Updates the lobby list panel state
void LobbylistPanel::tick() {
    returnButton->tick();
    refreshButton->tick();

    const std::size_t count = lobbies.size();

    if (count > 0) connectButton0->tick();
    if (count > 1) connectButton1->tick();
    if (count > 2) connectButton2->tick();
    if (count > 3) connectButton3->tick();


    timeCursor += 1.f / 60.f;

    // blink cursor
    if (timeCursor > 0.5f) {
        showCursor = !showCursor;
        timeCursor = 0.f;
    }
}

/// @brief Called when entering the lobby list panel
void LobbylistPanel::on_enter() {
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
    uiController.inLobby = true;
}

/// @brief Called when exiting the lobby list panel
void LobbylistPanel::on_exit() {
}

/**
* @brief Draws the lobby list panel
* @param window The SFML render window
*/
void LobbylistPanel::draw(sf::RenderWindow& window) {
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

    const sf::Color darkBrown(74, 36, 22);
    const sf::Color goldNormal(254, 189, 59);
    const sf::Color goldFocused(255, 209, 63);
    const sf::Color creamNormal(254, 233, 198);
    const sf::Color creamFocused(255, 255, 219);


    // draw title text
    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    sf::Text title(*font); // a font is required to make a text object
    title.setString("Active Lobbies");
    title.setCharacterSize(90);

    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin({titleBounds.position.x + titleBounds.size.x / 2.f,
                   titleBounds.position.y + titleBounds.size.y / 2.f});
    title.setPosition({960, 150});
    title.setFillColor(darkBrown);
    title.setOutlineColor(sf::Color::White);
    title.setOutlineThickness(5.f);
    window.draw(title);
    

     // input box
    sf::RectangleShape box;
    box.setFillColor(sf::Color(30, 30, 30, 200));
    box.setOutlineColor(sf::Color::Red);
    box.setOutlineThickness(2.f);

    
    // Adapted roundedRectangle to accept fillColor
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

        //sf::RectangleShape rightOutline(sf::Vector2f(thickness, h - 2 * radius)); rightOutline.setFillColor(outlineColor); rightOutline.setPosition(sf::Vector2f(x + w - thickness / 2, y + radius)); window.draw(rightOutline);
    };

    // Adapted drawField with nested calls
    auto drawField = [&](const sf::FloatRect& rec, const std::string& label, const std::string& value, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;

        float padding = 6.f;

        // Outer rectangle (black outline, no fill needed again since outline draws on edges)
        roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(74, 36, 22), focused);

        // Middle rectangle (creamy yellow)
        roundedRectangle(sf::FloatRect({x + padding, y + padding}, {w - 2 * padding, h - 2 * padding}), focused ? sf::Color(255, 209, 63) : sf::Color(254, 189, 59), focused);

        // Inner rectangle (lighter creamy)
        roundedRectangle(sf::FloatRect({x + 2 * padding, y + 2 * padding}, {w - 4 * padding, h - 4 * padding}), focused ? sf::Color(255, 255, 219) : sf::Color(254, 233, 198), focused);

        // Label
        sf::Text lab(*font);
        lab.setString(label);
        lab.setCharacterSize(40);

        lab.setPosition(sf::Vector2f(x + 70, y - 60.f));
        lab.setFillColor(sf::Color::White);
        lab.setOutlineColor(sf::Color::Black);
        lab.setOutlineThickness(5.f);
        window.draw(lab);

        // Input text
        std::string display = value;
        if (focused && showCursor) display.push_back('|');
        sf::Text txt(*font);
        txt.setString(display);
        txt.setCharacterSize(24);
        txt.setPosition(sf::Vector2f(x + 24.f, y + 8.f));
        txt.setFillColor(sf::Color::Black);
        window.draw(txt);
    };
    
    auto drawFieldBox = [&](const sf::FloatRect& rec, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float x = position.x;
        float y = position.y;
        float w = size.x;
        float h = size.y;

        roundedRectangle(sf::FloatRect({x, y}, {w, h}), sf::Color(254, 189, 59), focused);
    };

    drawFieldBox(lobbySquare0, focusField == 6);
    drawFieldBox(lobbySquare1, focusField == 7);
    drawFieldBox(lobbySquare2, focusField == 4);
    drawFieldBox(lobbySquare3, focusField == 5);

    returnButton->draw(window);
    refreshButton->draw(window);

    const std::size_t count = lobbies.size();
    if (count > 0) connectButton0->draw(window);
    if (count > 1) connectButton1->draw(window);
    if (count > 2) connectButton2->draw(window);
    if (count > 3) connectButton3->draw(window);

    if (count > 0)
        drawField(lobbyPasswordFieldSquare0, "Password", lobbyPasswordField0, focusField == 0);
    if (count > 1)
        drawField(lobbyPasswordFieldSquare1, "Password", lobbyPasswordField1, focusField == 1);
    if (count > 2)
        drawField(lobbyPasswordFieldSquare2, "Password", lobbyPasswordField2, focusField == 2);
    if (count > 3)
        drawField(lobbyPasswordFieldSquare3, "Password", lobbyPasswordField3, focusField == 3);

    ///////////////////////////////////
    // Lobby Display Positions 
    const std::vector<sf::Vector2f> lobbyPositions = {
        {530, 250},
        {1390, 250},
        {530, 630},
        {1390, 630}
    };

    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"))) {
        
        size_t count = 0;
        for (const auto& lobby : this->lobbies) {

            if (count >= lobbyPositions.size()) {
                break; 
            }

            // Create and configure the SFML Text object
            sf::Text text(*ft);
            
            // Set the lobby name as the string to draw
            text.setString(lobby.name);
            
            text.setCharacterSize(60);
            text.setFillColor(darkBrown);
            text.setOutlineColor(sf::Color::White);
            text.setOutlineThickness(5.f); // Added a small outline for better visibility

            // Center the origin
            sf::FloatRect textBounds = text.getLocalBounds();
            text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
                            textBounds.position.y + textBounds.size.y / 2.f});

            // Set the position from the predefined list
            text.setPosition(lobbyPositions[count]);

            // Draw the text
            window.draw(text);

            count++; // Move to the next position for the next lobby
        }
    }
}

/**
* @brief Handles input events for the lobby list panel
* @param event The SFML event to handle
* @param window The SFML render window
*/
void LobbylistPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (event.is<sf::Event::MouseButtonPressed>()) {
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);


        const std::size_t count = lobbies.size();

        // change focused field based on mouse position
        if (count > 0 && lobbyPasswordFieldSquare0.contains(worldPos)) {
            focusField = 0;
        } else if (count > 1 && lobbyPasswordFieldSquare1.contains(worldPos)) {
            focusField = 1;
        } else if (count > 2 && lobbyPasswordFieldSquare2.contains(worldPos)) {
            focusField = 2;
        } else if (count > 3 && lobbyPasswordFieldSquare3.contains(worldPos)) {
            focusField = 3;
        } else {
            focusField = -1;
        }
    }

      // check if fields are valid and store them
    if (event.is<sf::Event::TextEntered>() && focusField != -1) {
        const std::size_t count = lobbies.size();
        if (focusField >= static_cast<int>(count)) return;

        if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            uint32_t unicode = entered->unicode;

            if (unicode >= 32 && unicode != 127) {

                std::string* currInput = nullptr;
                switch (focusField) {
                    case 0: currInput = &lobbyPasswordField0; break;
                    case 1: currInput = &lobbyPasswordField1; break;
                    case 2: currInput = &lobbyPasswordField2; break;
                    case 3: currInput = &lobbyPasswordField3; break;
                }

                if (currInput) {
                    char c = static_cast<char>(unicode);

                    if (currInput->size() >= 20) {
                        uiController.setNotificationColor(sf::Color::Red);
                        uiController.displayNotification("Maximum character length is 20!");
                    } else {
                        currInput->push_back(c);
                    }
                }
            }
        }
    }

    // backspace logic
    if (event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Backspace && focusField != -1) {
                const std::size_t count = lobbies.size();
                if (focusField >= static_cast<int>(count)) return;

                switch (focusField) {
                case 0: if (!lobbyPasswordField0.empty()) lobbyPasswordField0.pop_back(); break;
                case 1: if (!lobbyPasswordField1.empty()) lobbyPasswordField1.pop_back(); break;
                case 2: if (!lobbyPasswordField2.empty()) lobbyPasswordField2.pop_back(); break;
                case 3: if (!lobbyPasswordField3.empty()) lobbyPasswordField3.pop_back(); break;
                }
            }
        }
    }

    
    returnButton->handle_event(event, window);
    refreshButton->handle_event(event, window);

    const std::size_t count = lobbies.size();
    if (count > 0) connectButton0->handle_event(event, window);
    if (count > 1) connectButton1->handle_event(event, window);
    if (count > 2) connectButton2->handle_event(event, window);
    if (count > 3) connectButton3->handle_event(event, window);
}

//void LobbylistPanel::show() {}
//void LobbylistPanel::hide() {}

/// @brief Sends a request to refresh the list of lobbies from the server
void LobbylistPanel::refresh() {
    std::cout << "Called: Refresh" << std::endl;
    isLoading = true;
    uiController.setNotificationColor(sf::Color::White);
    uiController.displayNotification("Refreshing...");

    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client!");
        return;
    }

    Message msg;
    msg.type = rummikub::common::MessageType::GETLOBBIESREQUEST;
    msg.payload = nlohmann::json::object();

    try {
        bool success = nc->sendMessage(msg);

        if (!success) {
            std::cout << "Could not send message" << std::endl;
        } else {
            std::cout << "Sent message of type: " << msg.type << std::endl;
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Send failed: ") + e.what());
    }
}

/**
* @brief Handles the reception of lobby information from the server
* @param newLobbies The vector of LobbyInfo objects received from the server
*/
void LobbylistPanel::onLobbiesInfo(const std::vector<LobbyInfo>& newLobbies) {
    this->lobbies = newLobbies;  // stored 
    this->isLoading = false;

    lobbyPasswordField0.clear();
    lobbyPasswordField1.clear();
    lobbyPasswordField2.clear();
    lobbyPasswordField3.clear();
    lobbyPasswordField.clear();
    focusField = -1;
}

/// @brief Selects a lobby by its ID
/// @param lobbyId The ID of the lobby to select
void LobbylistPanel::selectLobby(std::string lobbyId) {
    selectedLobbyId = lobbyId;
    std::cout << selectedLobbyId << std::endl;
}

/// @brief Sends a request to join the selected lobby
void LobbylistPanel::joinLobby() {
    
    std::cout << "Called: Joinlobby" << std::endl;

    isConnecting = true;

    //uiController.setNotificationColor(sf::Color::Red);
    //uiController.displayNotification("Uno!");

    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        std::cout << "Network client failed" << std::endl;
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client!");
        return;
        }
    
    //uiController.setNotificationColor(sf::Color::Green);
    //uiController.displayNotification("Uno!");
    isConnecting = false;

    Message msg;
    msg.type = rummikub::common::MessageType::JOINLOBBYREQUEST;

    nlohmann::json payload;

    std::string avatar;
    if (auto* app = uiController.getClientApp()) avatar = app->getLocalAvatar();
    
    payload["lobbyId"] = selectedLobbyId;
    payload["playerName"] = uiController.getClientApp()->getLocalName();
    payload["password"] = lobbyPasswordField;
    payload["avatar"]     = avatar;

    msg.payload = payload;

    try {
        nc->sendMessage(msg);
        uiController.setNotificationColor(sf::Color::Green);
        uiController.displayNotification("Refresh request sent");
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Refresh failed: ") + e.what());
    }

}

/// @brief Called when the client successfully joins a lobby
void LobbylistPanel::onJoinLobbySuccess() {
    uiController.setNotificationColor(sf::Color::Green);
    uiController.displayNotification("Joined lobby!");
    uiController.switchToPanel("lobby");
}