#pragma once

#include "client/panels/panel.h"
#include "client/panels/button.h"
#include <SFML/Graphics.hpp>

class LobbylistPanel: public Panel {
    public:
        LobbylistPanel(UiController& uiController);

        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

        void on_enter() override;
        void on_exit() override;

    private:
        std::unique_ptr<Button> returnButton;
};