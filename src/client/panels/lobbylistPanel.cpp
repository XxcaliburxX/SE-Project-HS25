#include<iostream>
#include <sstream>
#include <cstdlib>
#include "client/panels/lobbylistPanel.h"

#include <sys/stat.h>

#include "client/panels/lobbyInfo.h"
#include "client/uiController.h"
#include "client/networkClient.h"
#include "common/message.h"

using rummikub::common::Message;


LobbylistPanel::LobbylistPanel(UiController& uiController) : Panel(uiController) {

    refreshButton = std::make_unique<Button>(1750, 1000, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "pen-click.mp3", "Refresh", [&]() {

        
        
        // // Not working :(
        // [&]() {
        // // Call the refresh function on the current LobbylistPanel instance
        // this->refresh(); 
        // };

    }, uiController);

    returnButton = std::make_unique<Button>(150, 1000, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "pen-click.mp3", "Back", [&]() {
        uiController.switchToPanel("connection");
    }, uiController);

    // Test Lobby 1 (should appear at lobbyPositions[0])
    this->testlobbies.push_back({
        "TESTID01",        // id
        "Lobby One",  // name
        2,                 // players (2/4)
        "WAITING"          // state
    });

    // Test Lobby 2 (should appear at lobbyPositions[1])
    this->testlobbies.push_back({
        "TESTID02",
        "super Rummikub",
        4,                 // players (4/4)
        "WAITING"          // state
    });
    
    // Test Lobby 3 (should appear at lobbyPositions[2])
    this->testlobbies.push_back({
        "TESTID03",
        "Jen's Lobby",
        1,
        "WAITING"
    });
}

void LobbylistPanel::tick() {
    returnButton->tick();
    refreshButton->tick();
}

void LobbylistPanel::on_enter() {
   // uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
}

void LobbylistPanel::on_exit() {
}

void LobbylistPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("gradient_lobbylist.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    //returnButton
    returnButton->draw(window);
    refreshButton->draw(window);

    // draw title text
    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"));
    sf::Text title(*font); // a font is required to make a text object
    title.setString("Lobby List");
    title.setCharacterSize(60);

    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin({titleBounds.position.x + titleBounds.size.x / 2.f,
                   titleBounds.position.y + titleBounds.size.y / 2.f});
    title.setPosition({960, 150});
    title.setFillColor(sf::Color::Black);
    title.setOutlineColor(sf::Color::White);
    title.setOutlineThickness(5.f);
    window.draw(title);
    
    // Lobby Display Positions 
    const std::vector<sf::Vector2f> lobbyPositions = {
        {500, 250},
        {1400, 250},
        {500, 630},
        {1400, 630}
    };

    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"))) {
        
        // Lobby iteration: CHANGE to lobbies for real run!!!!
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
            text.setFillColor(sf::Color::Black);
            text.setOutlineColor(sf::Color::White);
            text.setOutlineThickness(2.f); // Added a small outline for better visibility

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

void LobbylistPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnButton->handle_event(event, window);
    refreshButton->handle_event(event, window);
}

//void LobbylistPanel::show() {}
//void LobbylistPanel::hide() {}
void LobbylistPanel::refresh() {
    isLoading = true;
    uiController.setNotificationColor(sf::Color::Black);
    uiController.displayNotification("is Loading...");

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
            nc->sendMessage(msg);
            uiController.setNotificationColor(sf::Color::Green);
            uiController.displayNotification("Refresh request sent");
        } catch (const std::exception& e) {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification(std::string("Refresh failed: ") + e.what());
        }
}

void LobbylistPanel::onLobbiesInfo(const std::vector<LobbyInfo>& newLobbies) {
    this->lobbies = newLobbies;  // stored 
    this->isLoading = false;
}
//void LobbylistPanel::selectLobby(lobbyId) {}
//void LobbylistPanel::joinLobby() {}
//void LobbylistPanel::onJoinLobbySuccess() {}
