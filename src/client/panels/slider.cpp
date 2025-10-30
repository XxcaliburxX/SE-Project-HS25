#include "client/panels/slider.h"
#include "client/uiController.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Mouse.hpp>
// #include <iostream> // not used

Slider::Slider(int x, int y, int width, int height, UiController& uiController, float initialValue, std::function<void(float)> onChange)
    : x(x), y(y), width(width), height(height), value(initialValue), uiController(uiController), onChange(std::move(onChange))
{
    if (value < 0.f) value = 0.f;
    if (value > 1.f) value = 1.f;
}

void Slider::tick() {
    // nothing to animate for now
}

void Slider::draw(sf::RenderWindow& window) {
    // track
    sf::RectangleShape track(sf::Vector2f(static_cast<float>(width), static_cast<float>(height) * 0.25f));
    track.setPosition(sf::Vector2f(static_cast<float>(x), static_cast<float>(y) + (height - track.getSize().y) / 2.f));
    track.setFillColor(sf::Color(100, 100, 100));

    // filled portion
    sf::RectangleShape filled(sf::Vector2f(track.getSize().x * value, track.getSize().y));
    filled.setPosition(track.getPosition());
    filled.setFillColor(sf::Color(80, 160, 255));

    // knob
    float knobRadius = static_cast<float>(height) * 0.4f;
    float knobX = x + value * (width - knobRadius * 2.f);
    float knobY = static_cast<float>(y) + (height - knobRadius * 2.f) / 2.f;
    sf::CircleShape knob(knobRadius);
    knob.setPosition(sf::Vector2f(knobX, knobY));
    knob.setFillColor(sf::Color(220, 220, 220));
    knob.setOutlineThickness(2.f);
    knob.setOutlineColor(sf::Color(120, 120, 120));

    window.draw(track);
    window.draw(filled);
    window.draw(knob);
}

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

float Slider::getValue() const { return value; }

void Slider::setValue(float v) {
    if (v < 0.f) v = 0.f;
    if (v > 1.f) v = 1.f;
    value = v;
    if (onChange) onChange(value);
}
