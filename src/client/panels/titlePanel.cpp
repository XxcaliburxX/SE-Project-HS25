#include "client/panels/titlePanel.h"
#include "client/panels/button.h"
#include "client/panels/panel.h"
#include <iostream>
#include "client/panels/switch.h"
#include "client/uiController.h"
#include "client/soundmanager.h"
#include <cmath>

float twoPie = 6.28318530717958647692f;


TitlePanel::TitlePanel(UiController& uiController) : Panel(uiController) {
    hostButton = std::make_unique<Button>(960, 550, 0, 0, sf::Vector2f(0.4, 0.4), "title_button.png",
        "pen-click.mp3", "Host", [&]() {
        uiController.switchToPanel("panel2");
    }, uiController);

    joinButton = std::make_unique<Button>(960, 750, 0, 0, sf::Vector2f(0.4, 0.4), "title_button.png",
        "pen-click.mp3", "Join", [&]() {
        uiController.switchToPanel("panel2");
    }, uiController);

    settingsButton = std::make_unique<Button>(960, 950, 0, 0, sf::Vector2f(0.4, 0.4), "title_button.png",
        "pen-click.mp3", "Settings", [&]() {
        uiController.switchToPanel("panel2");
    }, uiController);

    fooSwitch = std::make_unique<Switch>(100, 100, 200, 80, "Switch_Slider.png", "button.png", "button2.png", "switch_on.mp3", "switch_off.mp3",
        []() {
            std::cout << "Switch turned on!" << std::endl;
        },
        []() {
            std::cout << "Switch turned off!" << std::endl;
        }
        , uiController);

    logoClock.restart();
}

void TitlePanel::tick(){
    hostButton->tick();
    joinButton->tick();
    settingsButton->tick();
    fooSwitch->tick();
    //std::cout << "Ticking TitlePanel." << std::endl;
}
void TitlePanel::on_enter() {
    std::cout << "Entering TitlePanel." << std::endl;
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("titlescreen_groove.mp3"));
    logoClock.restart();
}

void TitlePanel::on_exit() {
    std::cout << "Exiting TitlePanel." << std::endl;
}

void TitlePanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("title_background.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    // draw logo image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("title_logo.png"))) {
        sf::Sprite sprite(*texture);
        sprite.setOrigin({static_cast<float>(texture->getSize().x) / 2, static_cast<float>(texture->getSize().y) / 2});
        sprite.setPosition({960, 230});

        float t = logoClock.getElapsedTime().asSeconds();

        float rot = logoRotAmp * std::sin(twoPie * logoRotFreq * t);

        float scale = logoBaseScale + logoScaleAmp * std::sin(twoPie * logoScaleFreq * t);

        sprite.setRotation(sf::degrees(rot));
        sprite.setScale({scale, scale});

        window.draw(sprite);
    }

    // draw buttons
    hostButton->draw(window);
    joinButton->draw(window);
    settingsButton->draw(window);
    fooSwitch->draw(window);
}

void TitlePanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if(event.is<sf::Event::KeyPressed>()) {
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("pen-click.mp3"));
    }

    hostButton->handle_event(event, window);
    joinButton->handle_event(event, window);
    settingsButton->handle_event(event, window);
    fooSwitch->handle_event(event, window);
}