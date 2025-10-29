#include "client/panels/titlePanel.h"
#include "client/panels/button.h"
#include "client/panels/panel.h"
#include <iostream>
#include "client/uiController.h"
#include "client/soundmanager.h"

1
TitlePanel::TitlePanel(UiController& uiController) : Panel(uiController) {
    // middle of screen for button of this size is x:760 and y:515
    startbutton = std::make_unique<Button>(760, 715, 400, 50, "button.png", "pen-click.mp3", [&]() {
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
    window.clear(sf::Color::Red);

    //draw image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("meme.jpg"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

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