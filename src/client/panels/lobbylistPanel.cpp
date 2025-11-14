#include<iostream>
#include <sstream>
#include <cstdlib>
#include "client/panels/lobbylistPanel.h"

#include <sys/stat.h>

#include "client/uiController.h"
#include "client/networkClient.h"
#include "common/message.h"

using rummikub::common::Message;

LobbylistPanel::LobbylistPanel(UiController& uiController) : Panel(uiController) {

    //CONNECTBUTTON MISSING 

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
        uiController.switchToPanel("connection");
    }, uiController);
}

void CreditsPanel::tick() {
    returnButton->tick();
}

void LobbylistPanel::on_enter() {
   // uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
}

void LobbylistPanel::on_exit() {
}

void LobbylistPanel::draw(sf::RenderWindow& window) {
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

    //returnButton
    returnButton->draw(window);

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

    drawField(lobbyNameSquare, "Lobby Name", addressField, focusField == 0);
    drawField(lobbyPasswordFieldSquare, "Lobby Password", lobbyPasswordField, focusField == 1);
}

void CreditsPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnButton->handle_event(event, window);
}

void LobbylistPanel::show() {}
void LobbylistPanel::hide() {}
void LobbylistPanel::refresh() {}
void LobbylistPanel::onLobbiesInfo() {}
void LobbylistPanel::selectLobby(lobbyId) {}
void LobbylistPanel::joinLobby() {}
void LobbylistPanel::onJoinLobbySuccess() {}
