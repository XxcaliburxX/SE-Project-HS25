#pragma once

#include "client/panels/lobbyInfo.h"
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

        void onLobbiesInfo(const std::vector<LobbyInfo>& newLobbies);
        void refresh();

    private:
        std::unique_ptr<Button> returnButton;
        std::unique_ptr<Button> refreshButton;

        bool isLoading = false;

        std::vector<LobbyInfo> lobbies;
        std::vector<LobbyInfo> testlobbies;
};