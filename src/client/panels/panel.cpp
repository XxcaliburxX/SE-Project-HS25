#include "panel.h"
#include <iostream>
#include "client/uiController.h"

/*
This class serves as a baseclass for all panels in the UI.
Switches between panels can be requested in the UiController.
*/

Panel::Panel(UiController& uiController) : uiController(uiController) {}
Panel::~Panel() {}

void Panel::tick() {
    std::cout << "Ticking Panel Baseclass." << std::endl;
}
void Panel::draw(sf::RenderWindow& window) {
    std::cout << "Drawing Panel Baseclass." << std::endl;
}

void Panel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    std::cout << "Event received in Panel Baseclass." << std::endl;
}

void Panel::on_enter() {
    std::cout << "Entering Panel Baseclass." << std::endl;
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("lobby-luxury-jazz2.mp3"));
}

void Panel::on_exit() {
    std::cout << "Exiting Panel Baseclass." << std::endl;
    uiController.soundManager.stopAllMusic();
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
}