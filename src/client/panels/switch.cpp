#include "client/panels/switch.h"
#include "SFML/Graphics/Sprite.hpp"
#include "SFML/Graphics/Texture.hpp"
#include "client/imagemanager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics.hpp>
#include <stdlib.h>
#include <iostream>
#include <cstdint> 

/**
* @file switch.cpp
* @brief Implementation of the Switch UI component
*/

/**
* @class Switch
* @brief Represents a toggle switch UI component
*/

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
Switch::Switch(int x, int y, int width, int height, std::string circleImageName, std::string onImageName, std::string offImageName, std::string onSoundName, std::string offSoundName, std::function<void()> onTurnOn, std::function<void()> onTurnOff, UiController& uiController, bool initialState) :
    x(x), y(y), width(width), height(height), uiController(uiController),
    onTurnOn(std::move(onTurnOn)), onTurnOff(std::move(onTurnOff)), turned_on(initialState)
{
    circleImageId = uiController.imageManager.getIdFromFilename(circleImageName);
    onImageId = uiController.imageManager.getIdFromFilename(onImageName);
    offImageId = uiController.imageManager.getIdFromFilename(offImageName);
    onSoundId = uiController.soundManager.getIdFromFilename(onSoundName);
    offSoundId = uiController.soundManager.getIdFromFilename(offSoundName);

    if (initialState) {
        turned_on_progress = 1.0f;
    } else {
        turned_on_progress = 0.0f;
    }
}

/// @brief Ticks the switch state
void Switch::tick() {
    float speed = 0.05f;
    // Update switch state
    if (turned_on && turned_on_progress < 1.0f) {
        turned_on_progress += speed; // Adjust speed as needed
        if (turned_on_progress > 1.0f) turned_on_progress = 1.0f;
    } else if (!turned_on && turned_on_progress > 0.0f) {
        turned_on_progress -= speed; // Adjust speed as needed
        if (turned_on_progress < 0.0f) turned_on_progress = 0.0f;
    }
}

/**
* @brief Draws the switch on the given render window
* @param window The SFML render window
*/
void Switch::draw(sf::RenderWindow& window) {
    //onImage
    const sf::Texture* onTexture = uiController.imageManager.getTexture(onImageId);
    const sf::Texture* offTexture = uiController.imageManager.getTexture(offImageId);
    const sf::Texture* circleTexture = uiController.imageManager.getTexture(circleImageId);

    sf::Sprite onSprite(*onTexture);
    sf::Sprite offSprite(*offTexture);
    sf::Sprite circleSprite(*circleTexture);

    
    sf::FloatRect onSpriteBounds = onSprite.getLocalBounds();
    onSprite.setScale(sf::Vector2f(width / onSpriteBounds.size.x, height / onSpriteBounds.size.y));
    onSprite.setPosition(sf::Vector2f(x, y));
    onSprite.setColor(sf::Color(255, 255, 255, static_cast<uint8_t>((1-turned_on_progress) * 255)));
    

    sf::FloatRect offSpriteBounds = offSprite.getLocalBounds();
    offSprite.setScale(sf::Vector2f(width / offSpriteBounds.size.x, height / offSpriteBounds.size.y));
    offSprite.setPosition(sf::Vector2f(x, y));
    offSprite.setColor(sf::Color(255, 255, 255, static_cast<uint8_t>((turned_on_progress) * 255)));


    {
        sf::FloatRect sliderBounds = circleSprite.getLocalBounds();
        
        float slider_width = sliderBounds.size.x * (float(height) / sliderBounds.size.y);
        float slider_height = height;

        // set origin to middle of texture
        circleSprite.setOrigin({sliderBounds.size.x / 2.f, sliderBounds.size.y / 2.f});

        circleSprite.setScale(sf::Vector2f(slider_width / sliderBounds.size.x - 0.03f, slider_height / sliderBounds.size.y - 0.03f));
        float circleX = x + turned_on_progress * (width - slider_width) + slider_width / 2.f - 5.f;

        if (!turned_on) {
            circleX = x + turned_on_progress * (width - slider_width) + slider_width / 2.f + 5.f;
        }
        circleSprite.setPosition(sf::Vector2f(circleX, y + height / 2.0f));
    }

    window.draw(offSprite);
    window.draw(onSprite);
    window.draw(circleSprite);
}

/**
* @brief Handles an SFML event for the switch
* @param event The SFML event to handle
* @param window The SFML render window
*/
void Switch::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    sf::View view = window.getView();
    if (event.is<sf::Event::MouseButtonPressed>()) {
        // Convert mouse position to world coordinates
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, view);

        const sf::Texture* texture = uiController.imageManager.getTexture(onImageId);
        sf::FloatRect spriteBounds = sf::Sprite(*texture).getLocalBounds();

        // check if mouse within bounds
         if (worldPos.x >= x && worldPos.x <= x + width &&
            worldPos.y >= y && worldPos.y <= y + height) {
            turned_on = !turned_on;
            if (turned_on) {
                uiController.soundManager.play(onSoundId);
            } else {
                uiController.soundManager.play(offSoundId);
            }
            if (turned_on) {
                onTurnOn();
            } else {
                onTurnOff();
            }
        }
    }
}
