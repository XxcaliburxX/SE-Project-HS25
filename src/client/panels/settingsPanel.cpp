#include "client/panels/settingsPanel.h"
#include <SFML/System/Vector2.hpp>
#include <iostream>
#include "client/uiController.h"
#include "client/panels/switch.h"
#include "client/panels/slider.h"

SettingsPanel::SettingsPanel(UiController& uiController) : Panel(uiController) {
    returnbutton = std::make_unique<Button>(960, 950, 0,0, sf::Vector2f(0.6, 0.4),"title_button.png",
        "pen-click.mp3", "Return to Menu", [&]() {
        uiController.switchToPanel("title");
    }, uiController);

    musicSwitch = std::make_unique<Switch>(100, 100, 200, 80, "Switch_Slider.png", "button.png", "button2.png", "switch_on.mp3", "switch_off.mp3",
        [&]() {
            uiController.soundManager.play(uiController.soundManager.getIdFromFilename("titlescreen_groove.mp3"));
            std::cout << "Switch turned on!" << std::endl;
        },
        [&]() {
            uiController.soundManager.stopAllMusic();
            std::cout << "Switch turned off!" << std::endl;
        }
        , uiController, true);

    volumeSlider = std::make_unique<Slider>(100, 250, 300, 40, uiController, 0.5f,
        [&](float v) {
            std::cout << "Volume slider changed to: " << v << std::endl;
        });
}

void SettingsPanel::tick(){
    colorValue++;
    returnbutton->tick();
    musicSwitch->tick();
    volumeSlider->tick();
}

void SettingsPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color(50, colorValue % 256, 100));
    returnbutton->draw(window);
    musicSwitch->draw(window);
    volumeSlider->draw(window);
}

void SettingsPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnbutton->handle_event(event, window);
    musicSwitch->handle_event(event, window);
    volumeSlider->handle_event(event, window);
}

void SettingsPanel::on_enter() {
}
void SettingsPanel::on_exit() {
    std::cout << "Exiting Settings" << std::endl;
}