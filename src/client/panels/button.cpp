#include "client/panels/button.h"
#include <SFML/Graphics.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <iostream>

Button::Button(int x, int y, int width, int height, std::string imageName, std::string soundName, std::function<void()> onClick, UiController& uiController) : x(x), y(y), width(width), height(height), uiController(uiController), onClick(std::move(onClick)) {
    imageid = uiController.imageManager.getIdFromFilename(imageName);
    soundid = uiController.soundManager.getIdFromFilename(soundName);
}

void Button::tick() {
    // Update button state
}

void Button::draw(sf::RenderWindow& window) {
    // sf::RectangleShape buttonShape(sf::Vector2f(width, height));
    // buttonShape.setPosition(sf::Vector2f(x, y));
    // window.draw(buttonShape);

    if (const sf::Texture* texture = uiController.imageManager.getTexture(imageid)) {
        sf::Sprite sprite(*texture);
        sprite.setPosition(sf::Vector2f(static_cast<float>(x), static_cast<float>(y)));
        sf::Vector2f targetSize(static_cast<float>(width), static_cast<float>(height));
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));
        window.draw(sprite);
    }
}

void Button::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    sf::View view = window.getView();
    if (event.is<sf::Event::MouseButtonPressed>()) {
        // Convert mouse position to world coordinates
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, view);

        if (worldPos.x >= x && worldPos.x <= x + width &&
            worldPos.y >= y && worldPos.y <= y + height) {
            uiController.soundManager.play(soundid);
            onClick();
        }
    }
}
