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

class NetworkClient;
class Panel;
class ClientApp;

using rummikub::common::Message;
using rummikub::common::GameState;

/* This class defines the ui controller which manages the window, sound manager, image manager,
 * font manager and the various ui panels.
 */

class UiController{
    public:
        UiController(const std::filesystem::path& assetPath, ClientApp* app);
        ~UiController();

        SoundManager soundManager;
        ImageManager imageManager;
        FontManager fontManager;

        bool inSettings = false;
        bool inLobby = false;
        bool inGame = false;

        // main ui loop, runs until window is closed
        void loop();

        // set reference to network client
        void setNetworkClient(NetworkClient* client);

        // methods used by the message handler
        void updateFromGameState(const GameState& gs);
        void updateFromPrivateState(const nlohmann::json& ps);
        void displayNotification(const std::string& text);

        // panel control
        void switchToPanel(const std::string& panelName);
        Panel* getPanel(const std::string& panelName);

        // getters
        NetworkClient* getNetworkClient() const {return networkClient;}
        ClientApp* getClientApp() const {return clientApp;}

        void setNotificationColor(sf::Color color);

        bool areAssetsLoaded() const {return assetsLoaded.load();}

        ChatOverlay& getChatOverlay() {return chatOverlay;}

        Panel* getCurrentPanel() const {return currentPanel;}

        void requestQuit();
        bool quitRequested() const;

    private:
        // calls handleMessages() from message handler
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

        void drawNotification(sf::RenderWindow& window);

        std::atomic<bool> assetsLoaded{false};
        std::atomic<bool> managersLoaded{false};
        bool panelsInitialized = false;

        std::optional<sf::Cursor> customCursor;
        bool customCursorInitialized = false;

        void initCustomCursor();

        ChatOverlay chatOverlay;

        bool shouldQuit = false;
};