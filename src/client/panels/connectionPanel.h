#pragma once

#include "client/panels/panel.h"
#include "client/panels/button.h"
#include <SFML/Graphics.hpp>

/* Defines the connection panel which is displayed when either attempting to host or
 * join a lobby. Contains all necessary input fields to create a lobby or request the
 * current active lobby list.
 */

class ConnectionPanel : public Panel {
    public:
        ConnectionPanel(UiController& uiController);
        enum class Mode {HOST, JOIN};

        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

        void on_enter() override;
        void on_exit() override;

        void toggleHost();
        void toggleJoin();

    private:
        Mode mode = Mode::HOST; // defaults to host view

        std::string addressField;
        std::string portField;
        std::string lobbyField;
        std::string lobbyPasswordField;
        std::string nameField;

        bool isConnecting = false;

        int focusField = -1; // 0-4 based on order above
        bool showCursor = true;
        float timeCursor = 0.0f;

        std::unique_ptr<Button> connectButton;
        std::unique_ptr<Button> backButton;

        // input fields
        sf::FloatRect addressFieldSquare;
        sf::FloatRect portFieldSquare;
        sf::FloatRect lobbyFieldSquare;
        sf::FloatRect lobbyPasswordFieldSquare;
        sf::FloatRect nameFieldSquare;

        // summarised field validation and connection handling here
        void handleConnect();
};