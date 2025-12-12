#pragma once
#include "client/panels/panel.h"
#include "client/panels/button.h"
#include "client/panels/switch.h"

/**
* @file titlePanel.h
* @brief Header file for the TitlePanel class
* Defines the main title screen of the game. Contains options to host or join a lobby
* as well as adjusting in-game settings. It is the first panel to be displayed on startup.
*/

/**
* @class TitlePanel
* @brief Represents the title panel in the UI
*/
class TitlePanel : public Panel {
private:
    std::unique_ptr<Button> hostButton;
    std::unique_ptr<Button> joinButton;
    std::unique_ptr<Button> settingsButton;
    std::unique_ptr<Button> creditsButton;
    std::unique_ptr<Button> quitButton;

    sf::Clock logoClock;
    float logoBaseScale = 0.9f;     // scale
    float logoScaleAmp = 0.03f;     // scale oscillation
    float logoScaleFreq = 0.4f;     // scale Hz

    float logoRotAmp = 4.0f;        // rotation
    float logoRotFreq = 0.4f;       // rotation Hz

    long filipTime;
    bool laughed = true;

public:
    /**
    * @brief Constructs a TitlePanel object
    * @param uiController Reference to the UI controller
    * Constructs the title panel with buttons for hosting, joining, settings, credits, and debug
    */
    TitlePanel(UiController& uiController);
    
    /// @brief Ticks the title panel state
    void tick() override;

    /**
    * @brief Draws the title panel on the given render window
    * @param window The SFML render window
    */
    void draw(sf::RenderWindow& window) override;

    /**
    * @brief Handles input events for the title panel
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    /// @brief Called when entering the title panel
    void on_enter() override;

    /// @brief Called when exiting the title panel
    void on_exit() override;
};