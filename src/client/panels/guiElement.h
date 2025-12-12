#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
/**
* @file guiElement.h
* @brief Header file for the GuiElement class
*/


/**
* @class GuiElement
* @brief Abstract base class for GUI elements
*/

class GuiElement{
public:
    /// @brief Virtual destructor
    virtual ~GuiElement() = default;
    /// @brief Updates the GUI element state
    virtual void tick() = 0;
    /// @brief Draws the GUI element
    /// @param window The SFML render window
    virtual void draw(sf::RenderWindow& window) = 0;

    /**
    * @brief Handles input events for the GUI element
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    virtual void handle_event(const sf::Event& event, sf::RenderWindow& window) = 0;
};