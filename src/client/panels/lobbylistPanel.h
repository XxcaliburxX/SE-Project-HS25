#pragma once
#include "client/panels/panel.h"
#include "client/panels/button.h"
#include "client/panels/switch.h"

class LobbylistPanel: public Panel {
public:
    LobbylistPanel(UiController& uiController);
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
    void on_enter() override;
    void on_exit() override;


private:
    std::unique_ptr<Button> backButton;

}