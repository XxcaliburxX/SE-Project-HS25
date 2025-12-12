#include "client/panels/slider.h"
#include "client/uiController.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Mouse.hpp>
// #include <iostream> // not used

/**
* @file slider.cpp
* @brief Implementation of the Slider class
* Implements a simple volume slider (used in the Settings Panel)
*/

/**
* @class Slider
* @brief Represents a slider UI component
*/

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
Slider::Slider(int x, int y, int width, int height, UiController& uiController,
    float initialValue, std::function<void(float)> onChange, const std::string& knobTexture)
    : x(x), y(y), width(width), height(height), value(initialValue), uiController(uiController),
    onChange(std::move(onChange)), knobTexture(knobTexture)
{
    if (value < 0.f) value = 0.f;
    if (value > 1.f) value = 1.f;
}

/// @brief Ticks the Slider state
void Slider::tick() {
    // nothing to animate for now
}

/**
* @brief Draws the Slider
* @param window The SFML render window
*/
void Slider::draw(sf::RenderWindow& window) {
    // track
    sf::RectangleShape track(sf::Vector2f(static_cast<float>(width), static_cast<float>(height) * 0.25f));
    track.setPosition(sf::Vector2f(static_cast<float>(x), static_cast<float>(y) + (height - track.getSize().y) / 2.f));
    track.setFillColor(sf::Color(254, 189, 59));
    track.setOutlineColor(sf::Color(254, 189, 59));
    track.setOutlineThickness(5.f);

    // filled portion
    sf::RectangleShape filled(sf::Vector2f(track.getSize().x * value, track.getSize().y));
    filled.setPosition(track.getPosition());
    filled.setFillColor(sf::Color(74, 36, 22));

    // knob
    float knobRadius = static_cast<float>(height) * 0.4f;
    float knobX = x + value * width - 30;
    float knobY = static_cast<float>(y) + (height - knobRadius * 2.f) / 2.f;
    sf::Vector2f knobCenter(knobX + knobRadius, knobY + knobRadius);

    window.draw(track);
    window.draw(filled);


    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename(knobTexture))) {
        sf::Sprite knobSprite(*texture);

        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        knobSprite.setOrigin({textureX / 2, textureY / 2});

        float scaleFactor = knobRadius * 2 / textureX;
        knobSprite.setScale({scaleFactor, scaleFactor});

        knobSprite.setPosition(knobCenter);
        window.draw(knobSprite);
    } else {
        sf::CircleShape knob(knobRadius);
        knob.setOrigin({knobRadius, knobRadius});
        knob.setPosition(knobCenter);
        knob.setFillColor(sf::Color(220, 220, 220));
        knob.setOutlineThickness(2.f);
        knob.setOutlineColor(sf::Color(120, 120, 120));
        window.draw(knob);
    }
}

/**
* @brief Handles input events for the Slider
* @param event The SFML event to handle
* @param window The SFML render window
*/
void Slider::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    sf::View view = window.getView();

    if (event.is<sf::Event::MouseButtonPressed>()) {
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, view);

        // check if mouse is within slider bounds
        if (worldPos.x >= x && worldPos.x <= x + width && worldPos.y >= y && worldPos.y <= y + height) {
            dragging = true;
            // update value immediately
            float rel = (worldPos.x - static_cast<float>(x)) / static_cast<float>(width);
            if (rel < 0.f) rel = 0.f;
            if (rel > 1.f) rel = 1.f;
            value = rel;
            if (onChange) onChange(value);
        }
    } else if (event.is<sf::Event::MouseButtonReleased>()) {
        if (dragging) dragging = false;
    } else if (event.is<sf::Event::MouseMoved>()) {
        if (dragging) {
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, view);
            float rel = (worldPos.x - static_cast<float>(x)) / static_cast<float>(width);
            if (rel < 0.f) rel = 0.f;
            if (rel > 1.f) rel = 1.f;
            value = rel;
            if (onChange) onChange(value);
        }
    }
}

/// @brief Gets the current value of the Slider
float Slider::getValue() const { return value; }

/**
* @brief Sets the value of the Slider
* @param v The new value to set (0.0 to 1.0)
*/
void Slider::setValue(float v) {
    if (v < 0.f) v = 0.f;
    if (v > 1.f) v = 1.f;
    value = v;
    if (onChange) onChange(value);
}
