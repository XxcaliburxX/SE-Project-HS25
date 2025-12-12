#pragma once

#include <client/panels/guiElement.h>
#include <functional>

/**
* @file slider.h
* @brief Header file for the Slider class
* Implements a simple volume slider (used in the Settings Panel)
*/


class UiController;

/**
* @class Slider
* @brief Represents a slider UI component
*/
class Slider : public GuiElement {
public:
    /**
    * @brief Constructs a Slider object
    * @param x X position of the slider
    * @param y Y position of the slider
    * @param width Width of the slider
    * @param height Height of the slider
    * @param uiController Reference to the UiController managing the UI
    * @param initialValue Initial value of the slider (0.0 to 1.0)
    * @param onChange Callback function to call when the slider value changes
    * @param knobTexture Texture filename for the slider knob
    */
    Slider(int x, int y, int width, int height, UiController& uiController, float initialValue = 0.5f,
        std::function<void(float)> onChange = {}, const std::string& knobTexture = "");

    /// @brief Ticks the Slider state
    void tick() override;

    /**
    * @brief Draws the Slider
    * @param window The SFML render window
    */
    void draw(sf::RenderWindow& window) override;

    /**
    * @brief Handles input events for the Slider
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    /// @brief Gets the current value of the Slider
    float getValue() const;

    /**
    * @brief Sets the value of the Slider
    * @param v The new value to set (0.0 to 1.0
    */
    void setValue(float v);

private:
    int x, y, width, height;
    float value; // 0.0 .. 1.0
    bool dragging = false;
    UiController& uiController;
    std::function<void(float)> onChange;

    std::string knobTexture;
};
