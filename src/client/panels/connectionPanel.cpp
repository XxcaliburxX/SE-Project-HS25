#include<iostream>
#include <sstream>
#include <cstdlib>
#include "client/panels/connectionPanel.h"
#include "client/panels/lobbylistPanel.h"

#include <sys/stat.h>

#include "client/clientApp.h"
#include "client/uiController.h"
#include "client/networkClient.h"
#include "common/message.h"

/**
* @file connectionPanel.cpp
* @brief Implements the ConnectionPanel class for hosting or joining lobbies.
*/

using rummikub::common::Message;

/**
* @brief Constructs a ConnectionPanel object.
* @param uiController Reference to the UI controller for resource management.
*/
ConnectionPanel::ConnectionPanel(UiController& uiController) : Panel(uiController) {
    connectButton = std::make_unique<Button>(960, 872, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "ui-click.mp3", "Connect", [&]() {
            if (!isConnecting) handleConnect();
    }, uiController);

    backButton = std::make_unique<Button>(960, 1002, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "ui-click.mp3", "Back", [&]() {
            NetworkClient* nc = uiController.getNetworkClient();

            if (nc) {
                if (nc->isConnected()) {
                    nc->disconnectServer();
                    uiController.setNotificationColor(sf::Color::Red);
                    uiController.displayNotification("Disconnected from server");
                }
            }

            isConnecting = false;
            focusField = -1;
        uiController.switchToPanel("title");
    }, uiController);

    addressFieldSquare = sf::FloatRect({600, 300}, {720, 50});
    portFieldSquare = sf::FloatRect({600, 410}, {720, 50});
    lobbyFieldSquare = sf::FloatRect({600, 630}, {720, 50});
    lobbyPasswordFieldSquare = sf::FloatRect({600, 740}, {720, 50});
    nameFieldSquare = sf::FloatRect({600, 520}, {720, 50});

    avatarFiles = {
        "avatar_8_100.png",
        "avatar_1_100.png",
        "avatar_2_100.png",
        "avatar_3_100.png",
        "avatar_4_100.png",
        "avatar_5_100.png",
        //"avatar_6_100.png",
        //"avatar_7_100.png"
    };

    // 2x4 avatar grid layout
    const float startX = 1495.f;
    const float startY = 285.f;
    const float size   = 100.f;
    const float gapX   = 40.f;
    const float gapY   = 40.f;

    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 2; col++) {
            int idx = row * 2 + col;
            float x = startX + col * (size + gapX);
            float y = startY + row * (size + gapY);
            avatarRects[idx] = sf::FloatRect({x, y}, {size, size});
        }
    }

    selectedAvatarIndex = 0;
    if (auto* app = uiController.getClientApp()) {
        if (!avatarFiles.empty()) app->setLocalAvatar(avatarFiles[selectedAvatarIndex]);
    }
}

/// @brief Called when entering the connection panel.
void ConnectionPanel::on_enter() {

    if (uiController.inLobby) {
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
        uiController.inLobby = false;
    } else {
        uiController.soundManager.stopAllMusic();
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("newLobbyMusic.mp3"));
    }
}

/// @brief Called when exiting the connection panel.
void ConnectionPanel::on_exit() {
}

/// @brief Updates the connection panel state.
void ConnectionPanel::tick() {
    connectButton->tick();
    backButton->tick();

    timeCursor += 1.f / 60.f;

    // blink cursor
    if (timeCursor > 0.5f) {
        showCursor = !showCursor;
        timeCursor = 0.f;
    }
}


/// @brief Renders the connection panel on the given window.
/// @param window Reference to the SFML render window.
void ConnectionPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("gradient.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    // draw title text
    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    sf::Text title(*font); // a font is required to make a text object
    title.setString("Connect to server");
    title.setCharacterSize(90);

    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin({titleBounds.position.x + titleBounds.size.x / 2.f,
                   titleBounds.position.y + titleBounds.size.y / 2.f});
    title.setPosition({960, 150});
    title.setFillColor(sf::Color(74, 36, 22));
    title.setOutlineColor(sf::Color(255, 255, 255));
    title.setOutlineThickness(5.f);
    window.draw(title);

    // input box
    sf::RectangleShape box;
    box.setFillColor(sf::Color(30, 30, 30, 200));
    box.setOutlineColor(sf::Color::Red);
    box.setOutlineThickness(2.f);



    //////////////////
    
    /////////////////////////    

    
    
/**
* @brief Draws a rounded rectangle with the specified fill color and focus state.
* @param rec The rectangle bounds.
* @param fillColor The fill color of the rectangle.
* @param focused Whether the rectangle is focused (affects outline thickness).
*/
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

/**
* @brief Draws an input field with label and value, handling focus state.
* @param rec The rectangle bounds for the input field.
* @param label The label text for the input field.
* @param value The current value of the input field.
* @param focused Whether the input field is focused.
* Adapted drawField with nested calls
*/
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
    txt.setCharacterSize(24);
    txt.setPosition(sf::Vector2f(x + 24.f, y + 8.f));
    txt.setFillColor(sf::Color::Black);
    window.draw(txt);
};







    drawField(addressFieldSquare, "Server Address", addressField, focusField == 0);
    drawField(portFieldSquare, "Server Port", portField, focusField == 1);

    if (mode == Mode::HOST) {
        drawField(lobbyFieldSquare, "Lobby Name", lobbyField, focusField == 2);
        drawField(lobbyPasswordFieldSquare, "Lobby Password", lobbyPasswordField, focusField == 3);
        drawField(nameFieldSquare, "Username", nameField, focusField == 4);
    } else {
        drawField(nameFieldSquare, "Username", nameField, focusField == 4);
    }

    // draw buttons
    connectButton->draw(window);
    backButton->draw(window);

    if (isConnecting) {
        sf::Text connecting(*font);
        connecting.setString("Connecting...");
        connecting.setCharacterSize(22);
        connecting.setPosition(sf::Vector2f(960.f - connecting.getLocalBounds().size.x / 2.f, 760.f));
        window.draw(connecting);
    }

    // draw avatar title
    sf::Text avatarTitle(*font);
    avatarTitle.setString("Select Avatar");
    avatarTitle.setCharacterSize(60);

    sf::FloatRect avatarTitleBounds = avatarTitle.getLocalBounds();
    avatarTitle.setOrigin({avatarTitleBounds.position.x + avatarTitleBounds.size.x / 2.f,
                   avatarTitleBounds.position.y + avatarTitleBounds.size.y / 2.f});
    avatarTitle.setPosition({1615, 215});
    avatarTitle.setFillColor(sf::Color(74, 36, 22));
    avatarTitle.setOutlineColor(sf::Color(255, 255, 255));
    avatarTitle.setOutlineThickness(5.f);
    window.draw(avatarTitle);

    // draw avatar grid
    for (std::size_t i = 0; i < avatarFiles.size() && i < avatarRects.size(); i++) {
        const auto& rect = avatarRects[i];

        const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename(avatarFiles[i]));
        if (!tex) continue;

        sf::Sprite sprite(*tex);
        sf::Vector2f center(rect.position.x + rect.size.x * 0.5f, rect.position.y + rect.size.y * 0.5f);

        sprite.setOrigin({static_cast<float>(tex->getSize().x) * 0.5f, static_cast<float>(tex->getSize().y) * 0.5f});
        sprite.setPosition(center);

        window.draw(sprite);

        // border outline
        sf::RectangleShape border(rect.size);
        border.setPosition(rect.position);
        border.setFillColor(sf::Color::Transparent);

        bool selected = static_cast<int>(i) == selectedAvatarIndex;
        border.setOutlineThickness(5.f);
        border.setOutlineColor(selected ? sf::Color::Cyan : sf::Color::Black);

        window.draw(border);
    }
}

/**
* @brief Handles SFML events for the connection panel.
* @param event The SFML event to handle.
* @param window Reference to the SFML render window for coordinate mapping.
*/
void ConnectionPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (event.is<sf::Event::MouseButtonPressed>()) {
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);

        // change focused field based on mouse position
        if (addressFieldSquare.contains(worldPos)) {
            focusField = 0;
        } else if (portFieldSquare.contains(worldPos)) {
            focusField = 1;
        } else if (mode == Mode::HOST && lobbyFieldSquare.contains(worldPos)) {
            focusField = 2;
        } else if (mode == Mode::HOST && lobbyPasswordFieldSquare.contains(worldPos)) {
            focusField = 3;
        } else if (nameFieldSquare.contains(worldPos)) {
            focusField = 4;
        } else {
            focusField = -1;
        }

        // avatar selection
        for (std::size_t i = 0; i < avatarRects.size(); i++) {
            if (avatarRects[i].contains(worldPos)) {
                selectedAvatarIndex = static_cast<int>(i);
                if (auto* app = uiController.getClientApp()) {
                    if (i < avatarFiles.size()) app->setLocalAvatar(avatarFiles[i]);
                }
                uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));
                break;
            }
        }
    }

    // check if fields are valid and store them
    if (event.is<sf::Event::TextEntered>() && focusField != -1) {
        if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            uint32_t unicode = entered->unicode;

            if (unicode >= 32 && unicode != 127) {

                std::string* currInput = nullptr;
                switch (focusField) {
                    case 0: currInput = &addressField; break;
                    case 1: currInput = &portField; break;
                    case 2: currInput = &lobbyField; break;
                    case 3: currInput = &lobbyPasswordField; break;
                    case 4: currInput = &nameField; break;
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
                switch (focusField) {
                case 0: if (!addressField.empty()) addressField.pop_back(); break;
                case 1: if (!portField.empty()) portField.pop_back(); break;
                case 2: if (!lobbyField.empty()) lobbyField.pop_back(); break;
                case 3: if (!lobbyPasswordField.empty()) lobbyPasswordField.pop_back(); break;
                case 4: if (!nameField.empty()) nameField.pop_back(); break;
                }
            }
        }
    }

    connectButton->handle_event(event, window);
    backButton->handle_event(event, window);
}

/// @brief Handles the connection logic when the connect button is pressed.
void ConnectionPanel::toggleHost() {
    mode = Mode::HOST;
}

/// @brief Sets the mode to join.
void ConnectionPanel::toggleJoin() {
    mode = Mode::JOIN;
}

/// @brief Handles the connection logic when the connect button is pressed.
void ConnectionPanel::handleConnect() {
    if (addressField.empty() || portField.empty() || nameField.empty()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("All fields are required!");
        return;
    }

    if (mode == Mode::HOST) {
        if (lobbyField.empty() ||  lobbyPasswordField.empty()) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("All fields are required!");
            return;
        }
    }

    //Set localname 
    uiController.getClientApp()->setLocalName(nameField);

    // remove whitespaces
    auto trim = [](std::string& str) {
        while (!str.empty() && std::isspace((unsigned char)str.front())) str.erase(str.begin());
        while (!str.empty() && std::isspace((unsigned char)str.back())) str.pop_back();
    };

    trim(addressField);
    trim(portField);

    int port = 0;

    try {
        size_t idx = 0;
        long p = std::stol(portField, &idx);

        if (idx != portField.size()) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Port must be numeric!");
            return;
        }

        if (p <= 0 || p > 60000) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Port must be between 1 and 60000!");
            return;
        }

        port = static_cast<int>(p);
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Invalid port number!");
        return;
    }

    bool addressNumeric = !addressField.empty() &&
                            std::all_of(addressField.begin(), addressField.end(),
                                [](unsigned char c) {return std::isdigit(c);});

    if (addressNumeric) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Invalid address format: address looks numeric");
        isConnecting = false;
        return;
    }

    isConnecting = true;

    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client!");
        isConnecting = false;
        return;
    }

    bool successful = false;

    try {
        successful = nc->connectServer(addressField, static_cast<uint16_t>(port));
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Could not connect to server: ") + e.what());
        isConnecting = false;
        return;
    } catch (...) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Could not connect to server (unkown error)");
        isConnecting = false;
        return;
    }

    if (!successful) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Server does not exist!");
        isConnecting = false;
        return;
    }

    uiController.setNotificationColor(sf::Color::Green);
    uiController.displayNotification("Successfully connected to server!");

    uiController.getClientApp()->setUsedServerAddress(addressField);
    uiController.getClientApp()->setUsedServerPort(port);

    if (mode == Mode::HOST) {
        Message msg;
        msg.type = rummikub::common::MessageType::HOSTLOBBYREQUEST;

        std::string avatar;
        if (auto* app = uiController.getClientApp()) avatar = app->getLocalAvatar();

        msg.payload = {
            {"username", nameField},
            {"name", lobbyField},
            {"password", lobbyPasswordField},
            {"avatar", avatar}
        };

        try {
            bool success = nc->sendMessage(msg);

            if (!success) {
                std::cout << "Could not send message of type: " << msg.type << std::endl;
            } else {
                std::cout << "Sent message of type: " << msg.type << std::endl;
            }
        } catch (const std::exception& e) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification(std::string("Send failed: ") + e.what());
        }
    } else {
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

    isConnecting = false;
}