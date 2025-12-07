#pragma once

#include "client/panels/panel.h"
#include "client/panels/button.h"
#include <SFML/Graphics.hpp>
/** 
* @file connectionPanel.h
* @class ConnectionPanel
* @brief Declares the ConnectionPanel class for hosting or joining lobbies.
* Defines the connection panel which is displayed when either attempting to host or
* join a lobby. Contains all necessary input fields to create a lobby or request the
* current active lobby list.
*/

class ConnectionPanel : public Panel {
    public:
        /// @brief Constructs a ConnectionPanel object.
        /// @param uiController Reference to the UI controller for resource management.
        ConnectionPanel(UiController& uiController);

        /// @brief Enum representing the current mode of the connection panel.
        /// HOST: Hosting a lobby, JOIN: Joining a lobby.
        enum class Mode {HOST, JOIN};

        /// @brief Updates the connection panel state.
        void tick() override;

        /// @brief Renders the connection panel on the given window.
        /// @param window Reference to the SFML RenderWindow to draw on.
        void draw(sf::RenderWindow& window) override;

        /**
        * @brief Handles events for the connection panel.
        * @param event Reference to the SFML Event to handle.
        * @param window Reference to the SFML RenderWindow for coordinate mapping.
        */
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

        /// @brief Called when entering the connection panel.
        void on_enter() override;

        /// @brief Called when exiting the connection panel.
        void on_exit() override;

        /// @brief Switches the panel to host mode.
        void toggleHost();

        /// @brief Switches the panel to join mode.
        void toggleJoin();

    private:
        /// @brief Current mode of the connection panel (host or join). Defaults to host.
        Mode mode = Mode::HOST;

        /// @brief Input fields for server address
        std::string addressField = "127.0.0.1";

        /// @brief Input fields for server port
        std::string portField = "12345";

        /// @brief Input field for lobby name
        std::string lobbyField = "Basic Lobby";

        /// @brief Input field for lobby password
        std::string lobbyPasswordField = "1234";

        /// @brief Input field for player name
        std::string nameField = "Player 1";

        /// @brief Flag indicating if a connection attempt is in progress
        bool isConnecting = false;

        /// @brief Currently focused input field (-1 if none), 0-4 based on order above
        int focusField = -1;

        /// @brief Cursor visibility and timing for blinking effect
        bool showCursor = true;

        /// @brief Time accumulator for cursor blinking
        float timeCursor = 0.0f;

        /// @brief Button to initiate connection
        std::unique_ptr<Button> connectButton;

        /// @brief Button to go back to the previous panel
        std::unique_ptr<Button> backButton;

        /// @brief Input field for server address
        sf::FloatRect addressFieldSquare;

        /// @brief Input field for server port
        sf::FloatRect portFieldSquare;

        /// @brief Input field for lobby name
        sf::FloatRect lobbyFieldSquare;

        /// @brief Input field for lobby password
        sf::FloatRect lobbyPasswordFieldSquare;

        /// @brief Input field for player name
        sf::FloatRect nameFieldSquare;

        /// @brief Avatar selection fields
        std::vector<std::string> avatarFiles;
        std::array<sf::FloatRect, 8> avatarRects{};
        int selectedAvatarIndex = 0;

        /// @brief Summarised field validation and connection handling here
        void handleConnect();
};