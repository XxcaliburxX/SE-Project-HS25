#pragma once
#include "client/uiController.h"
#include <client/panels/guiElement.h>
#include <SFML/System/Vector2.hpp>

/**
* @file button.h
* @brief Declares the Button class for UI interactions.
*/

class Button: public GuiElement{
    private:
        /// @brief X/Y-coordinates of the button, width & height of button
        int x, y, width, height;

        /// @brief Scale factor for the button
        sf::Vector2f scale;

        /// @brief SFML Sprite representing the button
        std::optional<sf::Sprite> buttonSprite;

        /// @brief Text label displayed on the button
        std::string label;

        /// @brief Font filename for the button label
        std::string font;

        /// @brief Font size of the button label
        int fontSize;

        /// @brief IDs for sound and image resources
        int soundid;

        /// @brief ID for image resource
        int imageid;

        /// @brief Reference to the UI controller for resource management
        UiController& uiController;

        /// @brief Callback function to execute on button click
        std::function<void()> onClick;

        /// @brief Hover state of the button 
        bool mouseHovered = false;

        /// @brief Current hover animation state
        float hoverState = 0.f;

        /// @brief Speed of hover animation
        float hoverSpeed = 8.f;
    public:
        /**
        * @brief Constructs a Button object with specified parameters.
        * @param x X-coordinate of the button
        * @param y Y-coordinate of the button
        * @param width Width of the button (set to 0 to use scale)
        * @param height Height of the button (set to 0 to use scale)
        * @param scale Scale factor for the button (used if width and height are 0)
        * @param imageName Filename of the button image
        * @param soundName Filename of the button click sound
        * @param label Text label displayed on the button
        * @param onClick Callback function to execute on button click
        * @param uiController Reference to the UI controller for resource management
        * @param fontSize Font size of the button label
        * the button either gets scaled through scale (maintains image ratio) or through width and height. In each case the
        * other has to be set to 0.
        */
        Button(int x, int y, int width, int height, sf::Vector2f scale, std::string imageName, std::string soundName, std::string label, std::function<void()> onClick, UiController& uiController, int fontSize = 70);
        
        /// @brief Updates the button state, particularly for hover effects.
        void tick() override;

        /// @brief Renders the button onto the provided SFML window.
        /// @param window Reference to the SFML RenderWindow where the button will be drawn.
        void draw(sf::RenderWindow& window) override;

        /// @brief Handles SFML events for the button, including mouse hover and click detection.
        /// @param event Reference to the SFML Event to be handled
        /// @param window Reference to the SFML RenderWindow for coordinate mapping
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
};