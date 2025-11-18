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

    // TODO Connectionbutton
    // TODO RefreshButton

    returnButton = std::make_unique<Button>(150, 1000, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "pen-click.mp3", "Back", [&]() {
        uiController.switchToPanel("connection");
    }, uiController);
}

void LobbylistPanel::tick() {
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
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("gradient_lobbylist.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    //returnButton
    returnButton->draw(window);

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

    // draw lobby1 text
    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"))) {
        sf::Text text(*ft); // a font is required to make a text object
        text.setString("Lobby Name #1");
        text.setCharacterSize(60); // in pixels, not points!
        text.setFillColor(sf::Color::Black);
        text.setOutlineColor(sf::Color::White);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        text.setPosition({500, 250});

        window.draw(text);
    }

    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"))) {
        sf::Text text(*ft); // a font is required to make a text object
        text.setString("Lobby Name #2");
        text.setCharacterSize(60); // in pixels, not points!
        text.setFillColor(sf::Color::Black);
        text.setOutlineColor(sf::Color::White);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        text.setPosition({1400, 250});

        window.draw(text);
    }

    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"))) {
        sf::Text text(*ft); // a font is required to make a text object
        text.setString("Leame");
        text.setCharacterSize(60); // in pixels, not points!
        text.setFillColor(sf::Color::Black);
        text.setOutlineColor(sf::Color::White);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        text.setPosition({500, 630});

        window.draw(text);
    }

    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"))) {
        sf::Text text(*ft); // a font is required to make a text object
        text.setString("Lobby Name #4");
        text.setCharacterSize(60); // in pixels, not points!
        text.setFillColor(sf::Color::Black);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        text.setPosition({1400, 630});

        window.draw(text);
    }

}

void LobbylistPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnButton->handle_event(event, window);
}

//void LobbylistPanel::show() {}
//void LobbylistPanel::hide() {}
//void LobbylistPanel::refresh(lobbies.empty()) {}
void LobbylistPanel::onLobbiesInfo(const std::vector<LobbyInfo>& newLobbies) {
    this->lobbies = newLobbies;  // stored 
    this->isLoading = false;
}
//void LobbylistPanel::selectLobby(lobbyId) {}
//void LobbylistPanel::joinLobby() {}
//void LobbylistPanel::onJoinLobbySuccess() {}
