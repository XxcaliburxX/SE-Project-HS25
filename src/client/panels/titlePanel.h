#pragma once
#include "client/panels/panel.h"

class TitlePanel : public Panel {
public:
    TitlePanel(UiController& uiController);
    
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event) override;

    void on_enter() override;
    void on_exit() override;
};