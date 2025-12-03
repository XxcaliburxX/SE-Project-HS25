#include "client/panels/button.h"
#include <SFML/Graphics.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics.hpp>
#include <iostream>
#include <utility>
/**
* @file button.cpp
* @brief Implements the Button class for UI interactions.
*/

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
Button::Button(int x, int y, int width, int height, sf::Vector2f scale, std::string imageName, std::string soundName, std::string label, std::function<void()> onClick, UiController& uiController, int fontSize) :
    x(x), y(y), width(width), height(height), scale(scale), label(std::move(label)), fontSize(fontSize), uiController(uiController),
    onClick(std::move(onClick))
{
    imageid = uiController.imageManager.getIdFromFilename(imageName);
    soundid = uiController.soundManager.getIdFromFilename(soundName);
    font = "PassionOne-Regular.ttf";
}

/// @brief Updates the button state, particularly for hover effects.
void Button::tick() {
    // Update button highlight state
    float target = mouseHovered ? 1.f : 0.f;
    float factor = std::clamp(hoverSpeed * (1.f / 60.f), 0.f, 1.f);
    hoverState += (target - hoverState) * factor;
}

/// @brief Renders the button onto the provided SFML window.
/// @param window Reference to the SFML RenderWindow where the button will be drawn.
void Button::draw(sf::RenderWindow& window) {
    if (const sf::Texture* texture = uiController.imageManager.getTexture(imageid)) {
        buttonSprite = sf::Sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        buttonSprite->setOrigin({textureX / 2, textureY / 2});
        buttonSprite->setPosition(sf::Vector2f(static_cast<float>(x), static_cast<float>(y)));

        if (width != 0 && height != 0) {
            sf::Vector2f targetSize(static_cast<float>(width), static_cast<float>(height));
            sf::FloatRect localBounds = buttonSprite->getLocalBounds();
            buttonSprite->setScale(sf::Vector2f(targetSize.x / localBounds.size.x,
                                                targetSize.y / localBounds.size.y));
        } else {
            buttonSprite->setScale(scale);
        }

        window.draw(*buttonSprite);

        // label
        if (const sf::Font* ft = uiController.fontManager.getFont(
                uiController.fontManager.getIdFromFilename(font))) {
            sf::Text text(*ft);
            text.setString(label);
            text.setCharacterSize(fontSize);
            text.setFillColor(sf::Color::Black);
            text.setOutlineColor(sf::Color(255, 255, 255));
            text.setOutlineThickness(5.f);

            sf::FloatRect textBounds = text.getLocalBounds();
            text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
                            textBounds.position.y + textBounds.size.y / 2.f});
            text.setPosition(buttonSprite->getPosition());

            window.draw(text);
        }

        // highlight
        if (hoverState > 0.001f && buttonSprite) {
            float maxHighlight = 0.1f;
            float highlightState = std::clamp(hoverState * maxHighlight, 0.f, 1.f);
            auto alpha = static_cast<uint8_t>(highlightState * 255.f);

            sf::Sprite highlightSprite(*buttonSprite);
            highlightSprite.setColor(sf::Color(255, 255, 255, alpha));

            sf::RenderStates rs;
            rs.blendMode = sf::BlendAdd;

            window.draw(highlightSprite, rs);
        }
    } else {
        buttonSprite.reset();
    }
}

/**
* @brief Handles SFML events for the button, including mouse hover and click detection.
* @param event Reference to the SFML Event to be handled
* @param window Reference to the SFML RenderWindow for coordinate mapping
*/
void Button::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    sf::View view = window.getView();

    if (!buttonSprite) return;

    // check mouse hovering
    if (event.is<sf::Event::MouseMoved>()) {
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, view);

        sf::FloatRect spriteBounds = buttonSprite->getGlobalBounds();

        if (spriteBounds.contains(worldPos) && !mouseHovered) {
            mouseHovered = true;
        } else if (!spriteBounds.contains(worldPos) && mouseHovered) {
            mouseHovered = false;
        }
    }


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
