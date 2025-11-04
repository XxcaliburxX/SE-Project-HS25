#pragma once
#include "client/panels/button.h"
#include "client/panels/panel.h"
#include "client/panels/switch.h"
#include "client/panels/slider.h"

class SettingsPanel : public Panel {
private:
    int colorValue;
    std::unique_ptr<Button> returnbutton;

    std::unique_ptr<Switch> musicSwitch;
    std::unique_ptr<Switch> soundSwitch;

    std::unique_ptr<Slider> volumeSlider;
public:
    SettingsPanel(UiController& uiController);
    
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    void on_enter() override;
    void on_exit() override;
};