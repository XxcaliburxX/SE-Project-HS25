#include "client/panels/panel2.h"
#include <SFML/System/Vector2.hpp>
#include <iostream>
#include "client/uiController.h"

/**
* @file panel2.cpp
* @brief Implementation of the Panel2 class
*/

/**
* @brief Constructs a Panel2 object
* @param uiController Reference to the UiController managing the UI
*/
Panel2::Panel2(UiController& uiController) : Panel(uiController) {
    returnbutton = std::make_unique<Button>(400, 200, 50, 50, sf::Vector2f(0, 0),"title_button.png",
        "pen-click.mp3", "", [&]() {
        uiController.switchToPanel("title");
    }, uiController);

    creditsButton = std::make_unique<Button>(400, 300, 50, 50, sf::Vector2f(0, 0),"title_button.png",
        "pen-click.mp3", "Credits", [&]() {
        uiController.switchToPanel("credits");
    }, uiController);
}

/// @brief Ticks the Panel2 state
void Panel2::tick(){
    colorValue++;
    returnbutton->tick();
    creditsButton->tick();
}

/**
* @brief Draws the Panel2
* @param window The SFML render window
*/
void Panel2::draw(sf::RenderWindow& window) {
    window.clear(sf::Color(colorValue,colorValue*2,colorValue*3));
    returnbutton->draw(window);
    creditsButton->draw(window);

    //get font from font manager
    const sf::Font* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("BlackDahlia.ttf"));

    sf::Text text(*font); // a font is required to make a text object
    text.setString("Hello world!");
    text.setCharacterSize(50); // in pixels, not points!
    text.setFillColor(sf::Color::Red);
    text.setPosition(sf::Vector2f(100,100));
    window.draw(text);
    
    //create a rectangle around the text
    sf::RectangleShape rect;
    rect.setSize(sf::Vector2f(text.getGlobalBounds().size.x, text.getGlobalBounds().size.y));
    rect.setFillColor(sf::Color::Transparent);
    rect.setOutlineColor(sf::Color::White);
    rect.setOutlineThickness(2);
    rect.setPosition(sf::Vector2f(100, 100));
    window.draw(rect);
}

/**
* @brief Handles input events for the Panel2
* @param event The SFML event to handle
* @param window The SFML render window
*/
void Panel2::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnbutton->handle_event(event, window);
    creditsButton->handle_event(event, window);
}

/// @brief Called when entering the Panel2
void Panel2::on_enter() {
    uiController.soundManager.stopAllMusic();
    std::cout << "Entering Panel2." << std::endl;
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("lobby-luxury-jazz1.mp3"));
}

/// @brief Called when exiting the Panel2
void Panel2::on_exit() {
    std::cout << "Exiting Panel2." << std::endl;
    uiController.soundManager.stopAllMusic();
}