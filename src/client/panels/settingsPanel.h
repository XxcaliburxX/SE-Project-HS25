#pragma once
#include "client/panels/button.h"
#include "client/panels/panel.h"
#include "client/panels/switch.h"
#include "client/panels/slider.h"

/**
* @file settingsPanel.h
* @brief Header file for the SettingsPanel class
*/

/**
* @class SettingsPanel
* @brief Represents the settings panel in the UI
*/
class SettingsPanel : public Panel {
private:
    int colorValue;
    std::unique_ptr<Button> returnButton;

    std::unique_ptr<Switch> musicSwitch;
    std::unique_ptr<Switch> soundSwitch;

    std::unique_ptr<Slider> volumeSlider;
public:
    /// @brief Constructs a SettingsPanel object
    SettingsPanel(UiController& uiController);
    
    /// @brief Ticks the SettingsPanel state
    void tick() override;

    /**
    * @brief Draws the SettingsPanel
    * @param window The SFML render window
    */
    void draw(sf::RenderWindow& window) override;

    /**
    * @brief Handles input events for the SettingsPanel
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    /// @brief Called when entering the SettingsPanel
    void on_enter() override;
    
    /// @brief Called when exiting the SettingsPanel
    void on_exit() override;
};