#include "panel.h"
#include <iostream>
#include "client/uiController.h"

/**
* @file panel.cpp
* @brief Implementation of the Panel base class
* This class serves as a baseclass for all panels in the UI.
* Switches between panels can be requested in the UiController.
*/

/// @brief Constructs a Panel object
/// @param uiController Reference to the UiController managing the UI
Panel::Panel(UiController& uiController) : uiController(uiController) {}

/// @brief Destructs the Panel object
Panel::~Panel() {}

/// @brief Panel lifecycle methods
void Panel::tick() {
    std::cout << "Ticking Panel Baseclass." << std::endl;
}

/**
* @brief Draws the panel
* @param window The SFML render window
*/
void Panel::draw(sf::RenderWindow& window) {
    std::cout << "Drawing Panel Baseclass." << std::endl;
}

/**
* @brief Handles input events for the panel
* @param event The SFML event to handle
* @param window The SFML render window
*/
void Panel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    std::cout << "Event received in Panel Baseclass." << std::endl;
}

/**
* @brief Called when entering the panel
*/
void Panel::on_enter() {
    std::cout << "Entering Panel Baseclass." << std::endl;
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("lobby-luxury-jazz2.mp3"));
}

/// @brief Called when exiting the panel
void Panel::on_exit() {
    std::cout << "Exiting Panel Baseclass." << std::endl;
    uiController.soundManager.stopAllMusic();
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
}