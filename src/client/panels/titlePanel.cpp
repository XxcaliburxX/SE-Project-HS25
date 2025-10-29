#include "client/panels/titlePanel.h"
#include "client/panels/button.h"
#include "client/panels/panel.h"
#include <iostream>
#include "client/uiController.h"
#include "client/soundmanager.h"

TitlePanel::TitlePanel(UiController& uiController) : Panel(uiController) {
    startbutton = std::make_unique<Button>(960, 840, 0, 0, sf::Vector2f(0.5, 0.5), "title_button.png", "pen-click.mp3", [&]() {
        uiController.switchToPanel("panel2");
    }, uiController);
}

void TitlePanel::tick(){
    startbutton->tick();
    //std::cout << "Ticking TitlePanel." << std::endl;
}
void TitlePanel::on_enter() {
    std::cout << "Entering TitlePanel." << std::endl;
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("lobby-classic-game-halloween.mp3"));
}

void TitlePanel::on_exit() {
    std::cout << "Exiting TitlePanel." << std::endl;
}

void TitlePanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw meme image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("meme2.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    // draw logo image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("title_logo.png"))) {
        sf::Sprite sprite(*texture);
        sprite.setOrigin({static_cast<float>(texture->getSize().x) / 2, static_cast<float>(texture->getSize().y / 2)});
        sprite.setScale({0.8f, 0.8f});
        sprite.setPosition({960, 300});

        // sf::Vector2f targetSize(1920, 1080);
        // sf::FloatRect bounds = sprite.getLocalBounds();
        // sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    startbutton->draw(window);
}

void TitlePanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if(event.is<sf::Event::KeyPressed>())
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("pen-click.mp3"));
    // if(event.is<sf::Event::MouseButtonPressed>()){
    //     uiController.switchToPanel("panel2");
    // }
    startbutton->handle_event(event, window);
}