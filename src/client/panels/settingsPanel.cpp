#include "client/panels/settingsPanel.h"
#include <SFML/System/Vector2.hpp>
#include <iostream>
#include "client/uiController.h"
#include "client/panels/switch.h"
#include "client/panels/slider.h"

/**
* @file settingsPanel.cpp
* @brief Implementation of the SettingsPanel class
*/


/**
* @brief Constructs a SettingsPanel object
* @param uiController Reference to the UiController managing the UI
*/
SettingsPanel::SettingsPanel(UiController& uiController) : Panel(uiController) {
    returnButton = std::make_unique<Button>(960, 982, 0, 0, sf::Vector2f(0.32, 0.32), "title_button.png",
        "ui-click.mp3", "Back", [&]() {

        uiController.switchToPanel("title");
    }, uiController);

    musicSwitch = std::make_unique<Switch>(860, 480, 200, 80, "tile_joker_b.png", "switchOff.png", "switchOn.png", "switch_on.mp3", "switch_off.mp3",
        [&]() {
            uiController.soundManager.setGlobalMusicON(true);
            uiController.soundManager.play(uiController.soundManager.getIdFromFilename("titlescreen_groove.mp3"));
            std::cout << "Switch turned on!" << std::endl;
        },
        [&]() {
            uiController.soundManager.setGlobalMusicON(false);
            std::cout << "Switch turned off!" << std::endl;
        }
        , uiController, true);

    soundSwitch = std::make_unique<Switch>(860, 700, 200, 80, "tile_joker_b.png", "switchOff.png", "switchOn.png", "switch_on.mp3", "switch_off.mp3",
        [&]() {
            uiController.soundManager.setGlobalSoundEffects(true);
        },
        [&]() {
            uiController.soundManager.setGlobalSoundEffects(false);
        }
        , uiController, true);

    volumeSlider = std::make_unique<Slider>(785, 250, 350, 100, uiController, 1.0f,
        [&](float v) {
            float percent = v * 100.f;

            uiController.soundManager.setAllMusicVolume(percent);

            std::cout << "Volume slider changed to: " << v << std::endl;
        }, "tile_joker_r.png");
}

/// @brief Ticks the SettingsPanel state
void SettingsPanel::tick(){
    colorValue++;
    returnButton->tick();
    musicSwitch->tick();
    volumeSlider->tick();
    soundSwitch->tick();
}

/**
* @brief Draws the SettingsPanel
* @param window The SFML render window
*/
void SettingsPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("newTitleBG.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    sf::RectangleShape darken(sf::Vector2f(1920.f, 1080.f));
    darken.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(darken);

    // draw settings window
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("settingsWindow.png"))) {
        sf::Sprite sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        sprite.setOrigin({textureX / 2, textureY / 2});

        sprite.setPosition(sf::Vector2f(static_cast<float>(960), static_cast<float>(460)));

        sprite.setScale({0.98, 0.98});

        window.draw(sprite);
    }

    // draw volume text
    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"))) {
        sf::Text text(*ft); // a font is required to make a text object
        text.setString("Volume: " + std::to_string(static_cast<int>(volumeSlider->getValue() * 100)) + "%");
        text.setCharacterSize(60); // in pixels, not points!
        text.setFillColor(sf::Color::Black);
        text.setOutlineColor(sf::Color::White);
        text.setOutlineThickness(3.f);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        text.setPosition({960, 200});

        window.draw(text);
    }

    // draw music switch text
    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"))) {
        sf::Text text(*ft); // a font is required to make a text object

        if (musicSwitch->turned_on) {
            text.setString("Toggle Music: On");
        } else {
            text.setString("Toggle Music: Off");
        }

        text.setCharacterSize(60);
        text.setFillColor(sf::Color::Black);
        text.setOutlineColor(sf::Color::White);
        text.setOutlineThickness(3.f);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        text.setPosition({960, 430});

        window.draw(text);
    }

    // draw sound switch text
    if (const sf::Font* ft = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"))) {
        sf::Text text(*ft); // a font is required to make a text object

        if (soundSwitch->turned_on) {
            text.setString("Toggle Sound: On");
        } else {
            text.setString("Toggle Sound: Off");
        }

        text.setCharacterSize(60);
        text.setFillColor(sf::Color::Black);
        text.setOutlineColor(sf::Color::White);
        text.setOutlineThickness(3.f);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        text.setPosition({960, 650});

        window.draw(text);
    }



    returnButton->draw(window);
    musicSwitch->draw(window);
    volumeSlider->draw(window);
    soundSwitch->draw(window);
}

/**
* @brief Handles input events for the SettingsPanel
* @param event The SFML event to handle
* @param window The SFML render window
*/
void SettingsPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnButton->handle_event(event, window);
    musicSwitch->handle_event(event, window);
    volumeSlider->handle_event(event, window);
    soundSwitch->handle_event(event, window);
}

/// @brief Called when entering the SettingsPanel
void SettingsPanel::on_enter() {
    std::cout << "Entering Settings" << std::endl;
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
    uiController.inSettings = true;
}

/// @brief Called when exiting the SettingsPanel
void SettingsPanel::on_exit() {
    std::cout << "Exiting Settings" << std::endl;
    //uiController.soundManager.stopAllMusic();
}