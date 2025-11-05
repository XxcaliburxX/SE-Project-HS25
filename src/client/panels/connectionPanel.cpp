#include<iostream>
#include <sstream>
#include <cstdlib>
#include "client/panels/connectionPanel.h"

#include <sys/stat.h>

#include "client/uiController.h"
#include "client/networkClient.h"
#include "common/message.h"

using rummikub::common::Message;

ConnectionPanel::ConnectionPanel(UiController& uiController) : Panel(uiController) {
    connectButton = std::make_unique<Button>(960, 872, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "pen-click.mp3", "Connect", [&]() {
            if (!isConnecting) handleConnect();
    }, uiController);

    backButton = std::make_unique<Button>(960, 1002, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "pen-click.mp3", "Back", [&]() {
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
    lobbyFieldSquare = sf::FloatRect({600, 520}, {720, 50});
    lobbyPasswordFieldSquare = sf::FloatRect({600, 630}, {720, 50});
    nameFieldSquare = sf::FloatRect({600, 740}, {720, 50});
}

void ConnectionPanel::on_enter() {
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
}

void ConnectionPanel::on_exit() {
}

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

void ConnectionPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("meme2.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    // draw title text
    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"));
    sf::Text title(*font); // a font is required to make a text object
    title.setString("Connect to server");
    title.setCharacterSize(60);

    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin({titleBounds.position.x + titleBounds.size.x / 2.f,
                   titleBounds.position.y + titleBounds.size.y / 2.f});
    title.setPosition({960, 150});
    title.setFillColor(sf::Color::Black);
    title.setOutlineColor(sf::Color::White);
    title.setOutlineThickness(5.f);
    window.draw(title);

    // input box
    sf::RectangleShape box;
    box.setFillColor(sf::Color(30, 30, 30, 200));
    box.setOutlineColor(sf::Color::White);
    box.setOutlineThickness(2.f);

    // inline function to draw input fields
    auto drawField = [&] (const sf::FloatRect& rec, const std::string& label, const std::string& value, bool focused) {
        box.setPosition(sf::Vector2f(rec.position.x, rec.position.y));
        box.setSize(sf::Vector2f(rec.size.x, rec.size.y));

        if (focused) {
            box.setOutlineColor(sf::Color(240,200,0));
        } else {
            box.setOutlineColor(sf::Color::White);
        }

        window.draw(box);

        // box label
        sf::Text lab(*font);
        lab.setString(label);
        lab.setCharacterSize(40);
        lab.setPosition(sf::Vector2f(rec.position.x, rec.position.y - 55.f));
        lab.setFillColor(sf::Color::Black);
        lab.setOutlineColor(sf::Color::White);
        lab .setOutlineThickness(5.f);
        window.draw(lab);

        std::string display = value;

        if (focused && showCursor) display.push_back('|');

        // box input
        sf::Text txt(*font);
        txt.setString(display);
        txt.setCharacterSize(24);
        txt.setPosition(sf::Vector2f(rec.position.x + 24.f, rec.position.y + 8.f));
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
}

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
    }

    // check if fields are valid and store them
    if (event.is<sf::Event::TextEntered>() && focusField != -1) {
        if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            uint32_t unicode = entered->unicode;

            if (unicode >= 32 && unicode != 127) {
                char c = static_cast<char>(unicode);

                switch (focusField) {
                case 0: addressField.push_back(c); break;
                case 1: portField.push_back(c); break;
                case 2: lobbyField.push_back(c); break;
                case 3: lobbyPasswordField.push_back(c); break;
                case 4: nameField.push_back(c); break;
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

void ConnectionPanel::toggleHost() {
    mode = Mode::HOST;
}

void ConnectionPanel::toggleJoin() {
    mode = Mode::JOIN;
}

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

    // TODO: add this after client and server message handlers are completed
    if (mode == Mode::HOST) {
        Message msg;
        msg.type = rummikub::common::MessageType::HOSTLOBBYREQUEST;
        msg.payload = {
            {"username", nameField},
            {"name", lobbyField},
            {"password", lobbyPasswordField}
        };

        try {
            nc->sendMessage(msg);
        } catch (const std::exception& e) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification(std::string("Send failed: ") + e.what());
        }
    } else {
        Message msg;
        msg.type = rummikub::common::MessageType::GETLOBBIESREQUEST;
        msg.payload = nlohmann::json::object();

        try {
            nc->sendMessage(msg);
        } catch (const std::exception& e) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification(std::string("Send failed: ") + e.what());
        }
    }

    isConnecting = false;
}