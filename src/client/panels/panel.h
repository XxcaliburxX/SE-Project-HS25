#pragma once
class Panel;
#include <SFML/Graphics.hpp>

class UiController;

/**
* @file panel.h
* @brief Header file for the Panel base class
* This class serves as a baseclass for all panels in the UI.
*/

/**
* @class Panel
* @brief Base class for all UI panels
*/
class Panel {
public:
    UiController& uiController;
    
    /// @brief Constructs a Panel object
    /// @param uiController Reference to the UiController managing the UI
    Panel(UiController& uiController);

    /// @brief Destructs the Panel object
    virtual ~Panel();

    // Override these in derived panels
    /// @brief Panel lifecycle methods
    virtual void tick();

    /**
    * @brief Draws the panel
    * @param window The SFML render window
    */
    virtual void draw(sf::RenderWindow& window);

    /**
    * @brief Handles input events for the panel
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    virtual void handle_event(const sf::Event& event, sf::RenderWindow& window);

    /// @brief Called when entering the panel
    virtual void on_enter();

    /// @brief Called when exiting the panel
    virtual void on_exit();
};