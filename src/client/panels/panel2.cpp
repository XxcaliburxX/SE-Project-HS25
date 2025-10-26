#include "client/panels/panel2.h"
#include <iostream>
#include "client/uiController.h"

Panel2::Panel2(UiController& uiController) : Panel(uiController) {
    returnbutton = std::make_unique<Button>(400, 200, 50, 50, "button.png", "pen-click.mp3", [&]() {
        uiController.switchToPanel("title");
    }, uiController);
}

void Panel2::tick(){
    colorValue++;
    returnbutton->tick();
}

void Panel2::draw(sf::RenderWindow& window) {
    window.clear(sf::Color(colorValue,colorValue*2,colorValue*3));
    returnbutton->draw(window);
}

void Panel2::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnbutton->handle_event(event, window);
}

void Panel2::on_enter() {
    uiController.soundManager.stopAllMusic();
}
void Panel2::on_exit() {
    std::cout << "Exiting Panel2." << std::endl;
}