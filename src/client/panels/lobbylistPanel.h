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
        void joinLobby();
        void selectLobby(std::string lobbyId);

        void onJoinLobbySuccess();

    private:
        std::unique_ptr<Button> returnButton;
        std::unique_ptr<Button> refreshButton;
        std::unique_ptr<Button> connectButton0;
        std::unique_ptr<Button> connectButton1;
        std::unique_ptr<Button> connectButton2;
        std::unique_ptr<Button> connectButton3;

        bool showCursor = true;
        float timeCursor = 0.0f;
        bool isLoading = false;
        bool isConnecting = false;
        int focusField = -1;

        std::string selectedLobbyId = "";
        std::string lobbyPasswordField = "";
        std::string lobbyPasswordField0 = "";
        std::string lobbyPasswordField1 = "";
        std::string lobbyPasswordField2 = "";
        std::string lobbyPasswordField3 = "";

        sf::FloatRect lobbyPasswordFieldSquare0;
        sf::FloatRect lobbyPasswordFieldSquare1;
        sf::FloatRect lobbyPasswordFieldSquare2;
        sf::FloatRect lobbyPasswordFieldSquare3;

        sf::FloatRect lobbySquare0;
        sf::FloatRect lobbySquare1;
        sf::FloatRect lobbySquare2;
        sf::FloatRect lobbySquare3;

        std::vector<LobbyInfo> lobbies;
};