#include "client/panels/panel2.h"
#include <iostream>
#include "client/uiController.h"

Panel2::Panel2(UiController& uiController) : Panel(uiController) {}

void Panel2::tick(){
    colorValue++;
}

void Panel2::draw(sf::RenderWindow& window) {
    window.clear(sf::Color(colorValue,colorValue*2,colorValue*3));
}

void Panel2::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if(event.is<sf::Event::MouseButtonPressed>()){
        uiController.switchToPanel("title");
    }
}

void Panel2::on_enter() {
    uiController.soundManager.stopAllMusic();
}
void Panel2::on_exit() {
    std::cout << "Exiting Panel2." << std::endl;
}