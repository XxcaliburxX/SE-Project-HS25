#pragma once
#include "client/uiController.h"
#include <client/panels/guiElement.h>
#include <SFML/System/Vector2.hpp>

/**
* @file switch.h
* @brief Header file for the Switch UI component
*/

/**
* @class Switch
* @brief Represents a toggle switch UI component
*/
class Switch: public GuiElement{
    private:
        int x, y, width, height;
        int onSoundId, offSoundId;
        int circleImageId, onImageId, offImageId;

        float turned_on_progress = 0;

        UiController& uiController;
        std::function<void()> onTurnOn;
        std::function<void()> onTurnOff;
    public:
        bool turned_on = false;
        /**
        * @brief Constructs a Switch object
        * @param x The x position of the switch
        * @param y The y position of the switch
        * @param width The width of the switch
        * @param height The height of the switch
        * @param circleImageName The image name for the switch circle (placed on the switch)
        * @param onImageName The image name for the "on" state
        * @param offImageName The image name for the "off" state
        * @param onSoundName The sound name for the "on" state
        * @param offSoundName The sound name for the "off" state
        * @param onTurnOn Callback function when the switch is turned on
        * @param onTurnOff Callback function when the switch is turned off
        * @param uiController Reference to the UI controller
        * @param initialState The initial state of the switch (on/off)
        */
        Switch(int x, int y, int width, int height, std::string circleImageName, std::string onImageName, std::string offImageName, std::string onSoundName, std::string offSoundName, std::function<void()> onTurnOn, std::function<void()> onTurnOff, UiController& uiController, bool initialState = false);

        /// @brief Ticks the switch state
        void tick() override;

        /**
        * @brief Draws the switch on the given render window
        * @param window The SFML render window
        */
        void draw(sf::RenderWindow& window) override;

        /**
        * @brief Handles an SFML event for the switch
        * @param event The SFML event to handle
        * @param window The SFML render window
        */
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
};