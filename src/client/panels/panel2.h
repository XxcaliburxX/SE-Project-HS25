#pragma once
#include "client/panels/button.h"
#include "client/panels/panel.h"

/**
* @file panel2.h
* @brief Header file for the Panel2 class
*/

/**
* @class Panel2
* @brief Represents Panel2 in the UI
*/
class Panel2 : public Panel {
private:
    int colorValue;
    std::unique_ptr<Button> returnbutton;
    std::unique_ptr<Button> creditsButton;
public:
    /// @brief Constructs a Panel2 object
    Panel2(UiController& uiController);
    
    /// @brief Ticks the Panel2 state
    void tick() override;

    /**
    * @brief Draws the Panel2
    * @param window The SFML render window
    */
    void draw(sf::RenderWindow& window) override;

    /**
    * @brief Handles input events for the Panel2
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    /// @brief Called when entering the Panel2
    void on_enter() override;

    /// @brief Called when exiting the Panel2
    void on_exit() override;
};