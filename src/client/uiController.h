#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <filesystem>
#include <map>
#include <string>
#include <atomic>
#include "soundmanager.h"
#include "imagemanager.h"
#include "fontmanager.h"
#include "panels/panel.h"
#include "common/gameState.h"
#include "common/message.h"
#include "client/chatOverlay.h"

/**
* @file uiController.h
* @brief Header file for the UiController class
* This class defines the ui controller which manages the window, sound manager, image manager,
* font manager and the various ui panels.
*/


class NetworkClient;
class Panel;
class ClientApp;

using rummikub::common::Message;
using rummikub::common::GameState;

/**
* @class UiController
* @brief Manages the user interface, including panels, notifications, and interactions with the network client.
*/
class UiController{
    public:
        /**
        * @brief Constructor for UiController.
        * @param assetPath The path to the assets directory.
        * @param app Pointer to the ClientApp instance.
        */
        UiController(const std::filesystem::path& assetPath, ClientApp* app);

        /// @brief Destructor for UiController.
        ~UiController();

        SoundManager soundManager;
        ImageManager imageManager;
        FontManager fontManager;

        bool inSettings = false;
        bool inLobby = false;
        bool inGame = false;

        // main ui loop, runs until window is closed
        /// @brief Main UI loop that runs until the window is closed.
        void loop();

        // set reference to network client
        /**
        * @brief Sets the network client for the UI controller.
        * @param client Pointer to the NetworkClient instance.
        */
        void setNetworkClient(NetworkClient* client);

        // methods used by the message handler
        /**
        * @brief Updates the UI controller based on the current game state.
        * @param gs The current game state.
        */
        void updateFromGameState(const GameState& gs);

        /**
        * @brief Updates the UI controller based on the private state.
        * @param ps The private state in JSON format.
        */
        void updateFromPrivateState(const nlohmann::json& ps);

        /**
        * @brief Displays a notification on the screen.
        * @param text The notification text to display.
        */
        void displayNotification(const std::string& text);

        // panel control
        /**
        * @brief Switches to the specified panel.
        * @param panelName The name of the panel to switch to.
        */
        void switchToPanel(const std::string& panelName);

        /**
        * @brief Retrieves a panel by its name.
        * @param panelName The name of the panel to retrieve.
        * @return Pointer to the requested panel, or nullptr if not found.
        */
        Panel* getPanel(const std::string& panelName);

        // getters
        /**
        * @brief Retrieves the network client.
        * @return Pointer to the NetworkClient instance.
        */
        NetworkClient* getNetworkClient() const {return networkClient;}

        /**
        * @brief Retrieves the client application.
        * @return Pointer to the ClientApp instance.
        */
        ClientApp* getClientApp() const {return clientApp;}

        /**
        * @brief Sets the color of the notification text.
        * @param color The color to set for the notification text.
        */
        void setNotificationColor(sf::Color color);

        /**
        * @brief Checks if all assets have been loaded.
        * @return True if all assets are loaded, false otherwise.
        */
        bool areAssetsLoaded() const {return assetsLoaded.load();}

        /**
        * @brief Checks if all managers have been loaded.
        * @return True if all managers are loaded, false otherwise.
        */
        ChatOverlay& getChatOverlay() {return chatOverlay;}

        /**
        * @brief Retrieves the current active panel.
        * @return Pointer to the current active Panel.
        */
        Panel* getCurrentPanel() const {return currentPanel;}

        /// @brief Requests the UI controller to quit.
        void requestQuit();

    private:
        // calls handleMessages() from message handler
        /// @brief Processes incoming messages from the network client.
        void processMessages() const;

        sf::RenderWindow window;
        std::map<std::string, Panel*> panels;
        Panel* currentPanel = nullptr;
        Panel* nextPanel = nullptr;

        NetworkClient* networkClient = nullptr;
        ClientApp* clientApp = nullptr;
        std::filesystem::path assetsPath;

        std::string notificationText;
        sf::Clock clock;
        bool notificationShown = false;
        float notificationDuration = 4.f;
        sf::Color notificationColor = sf::Color::White;

        /**
        * @brief Draws the notification on the screen.
        * @param window The SFML render window.
        */
        void drawNotification(sf::RenderWindow& window);

        std::atomic<bool> assetsLoaded{false};
        std::atomic<bool> managersLoaded{false};
        bool panelsInitialized = false;

        std::optional<sf::Cursor> customCursor;
        bool customCursorInitialized = false;

        /// @brief Initializes the custom cursor.
        void initCustomCursor();

        ChatOverlay chatOverlay;

        bool shouldQuit = false;
};