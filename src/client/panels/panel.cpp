#include "panel.h"
#include <iostream>

Panel::Panel(UiController& uiController) : uiController(uiController) {}
Panel::~Panel() {}

void Panel::draw(sf::RenderWindow& window) {
    std::cout << "Drawing Panel Baseclass." << std::endl;
}

void Panel::handle_event(const sf::Event& event) {
    std::cout << "Event received in Panel Baseclass." << std::endl;
}

void Panel::on_enter() {
    std::cout << "Entering Panel Baseclass." << std::endl;
}
void Panel::on_exit() {
    std::cout << "Exiting Panel Baseclass." << std::endl;
}