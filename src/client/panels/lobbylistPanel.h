#pragma once

#include "client/panels/lobbyInfo.h"
#include "client/panels/panel.h"
#include "client/panels/button.h"
#include <SFML/Graphics.hpp>

/**
* @file lobbylistPanel.h
* @brief Header file for the LobbylistPanel class
*/


/**
* @class LobbylistPanel
* @brief Represents the lobby list panel in the UI
*/

class LobbylistPanel: public Panel {
    public:
        /**
        * @brief Constructor for the LobbylistPanel class
        * @param uiController Reference to the UI controller
        */
        LobbylistPanel(UiController& uiController);

        /// @brief Updates the lobby list panel state
        void tick() override;

        /// @brief Draws the lobby list panel
        /// @param window The SFML render window
        void draw(sf::RenderWindow& window) override;

        /**
        * @brief Handles input events for the lobby list panel
        * @param event The SFML event to handle
        * @param window The SFML render window
        */
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

        /// @brief Called when entering the lobby list panel
        void on_enter() override;

        /// @brief Called when exiting the lobby list panel
        void on_exit() override;

        /**
        * @brief Handles the reception of lobby information from the server
        * @param newLobbies The vector of LobbyInfo objects received from the server
        */
        void onLobbiesInfo(const std::vector<LobbyInfo>& newLobbies);

        /// @brief Refreshes the lobby list from the server
        void refresh();

        /// @brief Joins the selected lobby
        void joinLobby();

        /// @brief Selects a lobby by its ID
        /// @param lobbyId The ID of the lobby to select
        void selectLobby(std::string lobbyId);

        /// @brief Called when successfully joined a lobby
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