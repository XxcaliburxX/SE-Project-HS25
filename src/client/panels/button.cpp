#include "client/panels/button.h"
#include <SFML/Graphics.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics.hpp>
#include <iostream>

// the button either gets scaled through scale (maintains image ratio) or through width and height. In each case the
// other has to be set to 0
Button::Button(int x, int y, int width, int height, sf::Vector2f scale, std::string imageName, std::string soundName, std::string label, std::function<void()> onClick, UiController& uiController) :
    x(x), y(y), width(width), height(height), scale(scale), label(label), uiController(uiController),
    onClick(std::move(onClick))
{
    imageid = uiController.imageManager.getIdFromFilename(imageName);
    soundid = uiController.soundManager.getIdFromFilename(soundName);
    font = "MuseoModerno-Bold.ttf";
}

void Button::tick() {
    // Update button state
}

void Button::draw(sf::RenderWindow& window) {
    // sf::RectangleShape buttonShape(sf::Vector2f(width, height));
    // buttonShape.setPosition(sf::Vector2f(x, y));
    // window.draw(buttonShape);

    // draw sprite
    if (const sf::Texture* texture = uiController.imageManager.getTexture(imageid)) {
        buttonSprite = sf::Sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        buttonSprite->setOrigin({textureX / 2, textureY / 2});

        buttonSprite->setPosition(sf::Vector2f(static_cast<float>(x), static_cast<float>(y)));

        if (width != 0 && height != 0) {
            sf::Vector2f targetSize(static_cast<float>(width), static_cast<float>(height));
            sf::FloatRect bounds = buttonSprite->getLocalBounds();
            buttonSprite->setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));
        } else
        {
            buttonSprite->setScale(scale);
        }

        window.draw(*buttonSprite);
    }

    // draw label
    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename(font))) {
        sf::Text text(*ft); // a font is required to make a text object
        text.setString(label);
        text.setCharacterSize(60); // in pixels, not points!
        text.setFillColor(sf::Color::Black);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        text.setPosition(buttonSprite->getPosition());

        window.draw(text);
    }
}

void Button::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    sf::View view = window.getView();
    if (event.is<sf::Event::MouseButtonPressed>()) {
        // Convert mouse position to world coordinates
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, view);

        sf::FloatRect spriteBounds = buttonSprite->getGlobalBounds();

        // check if mouse within sprite bounds
        if (spriteBounds.contains(worldPos)) {
            uiController.soundManager.play(soundid);
            onClick();
        }
    }
}
