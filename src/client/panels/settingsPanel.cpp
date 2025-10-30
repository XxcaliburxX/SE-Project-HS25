#include "client/panels/settingsPanel.h"
#include <SFML/System/Vector2.hpp>
#include <iostream>
#include "client/uiController.h"
#include "client/panels/switch.h"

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
}

void SettingsPanel::tick(){
    colorValue++;
    returnbutton->tick();
    musicSwitch->tick();
}

void SettingsPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color(50, colorValue % 256, 100));
    returnbutton->draw(window);
    musicSwitch->draw(window);
}

void SettingsPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnbutton->handle_event(event, window);
    musicSwitch->handle_event(event, window);
}

void SettingsPanel::on_enter() {
}
void SettingsPanel::on_exit() {
    std::cout << "Exiting Settings" << std::endl;
}