#pragma once
#include "client/panels/panel.h"

class Panel2 : public Panel {
public:
    Panel2(UiController& uiController);
    
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event) override;

    void on_enter() override;
    void on_exit() override;
};