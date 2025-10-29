#pragma once
#include "client/panels/panel.h"
#include "client/panels/button.h"

class TitlePanel : public Panel {
private:
    std::unique_ptr<Button> hostButton;
    std::unique_ptr<Button> joinButton;
    std::unique_ptr<Button> settingsButton;
public:
    TitlePanel(UiController& uiController);
    
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    void on_enter() override;
    void on_exit() override;
};