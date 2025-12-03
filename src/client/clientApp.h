#pragma once

#include <string>
#include <filesystem>
#include "common/gameState.h"

class UiController;
class NetworkClient;

using rummikub::common::GameState;

/* This class defines the client app which is the high-level application object.
 * It manages the player’s application state, manages the ui controller and network client.
 */

class ClientApp {
    public:
        explicit ClientApp(const std::filesystem::path &assetsPath);
        ~ClientApp();

        // start app, create ui controller and network client, run main ui loop
        int start(bool noSound = false);

        // stop app and cleanup
        void stop();

        // setters and getters
        void setLocalName(const std::string& name);
        const std::string& getLocalName() const;

        void setLocalId(int id);
        int getLocalId() const;

        void setLocalLobbyId(const std::string& id);
        const std::string& getLocalLobbyId() const;

        void setLocalLobbyName(const std::string& name);
        const std::string& getLocalLobbyName() const;

        // do we have anything else for this? does our lobby even have a name? xD
        // void setLocalLobbyName(const std::string& name) { localLobbyName = name; }
        // std::string getLocalLobbyName() const { return localLobbyName; }



        //void setGameState(const GameState& gs);
        //const GameState& getGameState() const;

        UiController* getUiController() const {return uiController.get();}

    private:
        std::string localName;          // player username
        int localId = -1;               // player id
        std::string localLobbyId;       // connected lobbyId
        std::string localLobbyName;
        std::unique_ptr<UiController> uiController;
        std::unique_ptr<NetworkClient> networkClient;
        //GameState gameState;            // current game state
        //std::string localLobbyName;

        std::filesystem::path assetsPath;
        bool started = false;
};