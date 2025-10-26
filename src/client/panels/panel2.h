#pragma once
#include "client/panels/panel.h"

class Panel2 : public Panel {
private:
    int colorValue;
public:
    Panel2(UiController& uiController);
    
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event) override;

    void on_enter() override;
    void on_exit() override;
};