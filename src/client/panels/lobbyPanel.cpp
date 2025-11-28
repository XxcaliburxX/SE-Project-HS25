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
#include "client/panels/lobbyPanel.h"


LobbyPanel::LobbyPanel(UiController& uiController) : Panel(uiController) {}

void LobbyPanel::on_enter() {
    uiController.soundManager.stopAllMusic();
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("newLobbyMusic.mp3"));
    
    ClientApp* app = uiController.getClientApp();
    if (app) {
        localPlayerName = app->getLocalName();
        lobbyId = app->getLocalLobbyId();
    }
    
    std::cout << "LobbyPanel: entered with lobbyId=" << lobbyId << std::endl;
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

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(
            uiController.imageManager.getIdFromFilename("gradient.png"))) {
        sf::Sprite sprite(*texture);
        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));
        window.draw(sprite);
    }

    // draw title text (EXACTLY like ConnectionPanel)
    sf::Font const* font = uiController.fontManager.getFont(
        uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    
    sf::Text title(*font); // a font is required to make a text object
    title.setString("Lobby isch cool");
    title.setCharacterSize(90);

    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin({titleBounds.position.x + titleBounds.size.x / 2.f,
                     titleBounds.position.y + titleBounds.size.y / 2.f});
    title.setPosition({960, 150});
    title.setFillColor(sf::Color(74, 36, 22));
    title.setOutlineColor(sf::Color(255, 255, 255));
    title.setOutlineThickness(5.f);
    window.draw(title);
}

void LobbyPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    // No buttons, no input handling needed
}
