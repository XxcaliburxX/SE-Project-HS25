#pragma once

#include "panel.h"
#include <string>

class UiController;

class LobbyPanel : public Panel {
public:
    explicit LobbyPanel(UiController& uiController);
    ~LobbyPanel() override = default;

    void on_enter() override;
    void on_exit() override;
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

private:
    std::string lobbyId;
    std::string localPlayerName;
    float timeCursor = 0.f;
    bool showCursor = true;
};
