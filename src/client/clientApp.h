#pragma once

#include <string>
#include <filesystem>
#include "common/gameState.h"

class UiController;
class NetworkClient;

/**
* @file clientApp.h
* @brief Defines the ClientApp class that manages the client application state.
* This class defines the client app which is the high-level application object.
* It manages the player’s application state, manages the ui controller and network client.
*/


using rummikub::common::GameState;

/**
* @class ClientApp
* @brief Manages the client application state
*/
class ClientApp {
public:

    /**
    * @brief Constructs a ClientApp object
    * @param assetsPath The path to the assets directory
    */
    explicit ClientApp(const std::filesystem::path &assetsPath);

    /// @brief Destructs the ClientApp object
    ~ClientApp();

    // start app, create ui controller and network client, run main ui loop
    /**
    * @brief Starts the client application
    * @param noSound Boolean flag to disable sound effects and music
    * @return Integer status code (0 for success)
    */
    int start(bool noSound = false);

    // stop app and cleanup
    /// @brief Disconnect from server and stop listener thread
    void stop();

    // setters and getters
    /**
    * @brief Sets the local player's name
    * @param name The name to set
    */
    void setLocalName(const std::string& name);

    /// @brief Gets the local player's name
    const std::string& getLocalName() const;

    /**
    * @brief Sets the local player's ID
    * @param id The ID to set
    */
    void setLocalId(int id);

    /// @brief Gets the local player's ID
    int getLocalId() const;

    /**
    * @brief Sets the local lobby ID
    * @param id The lobby ID to set
    */
    void setLocalLobbyId(const std::string& id);

    /// @brief Gets the local lobby ID
    const std::string& getLocalLobbyId() const;

    /**
    * @brief Sets the local lobby name
    * @param name The lobby name to set
    */
    void setLocalLobbyName(const std::string& name);

    /// @brief Gets the local lobby name
    const std::string& getLocalLobbyName() const;

    /**
    * @brief Sets the local player's avatar
    * @param avatar The avatar to set
    */
    void setLocalAvatar(const std::string& avatar);

    /// @brief Gets the local player's avatar
    const std::string& getLocalAvatar() const;

    /**
    * @brief Sets the server address used for connection
    * @param address The server address to set
    */
    void setUsedServerAddress(const std::string& address);

    /// @brief Gets the server address used for connection
    const std::string& getUsedServerAddress() const;

    /**
    * @brief Sets the server port used for connection
    * @param port The server port to set
    */
    void setUsedServerPort(const int& port);

    /// @brief Gets the server port used for connection
    const int& getUsedServerPort() const;

    /// @brief Gets the UI controller
    UiController* getUiController() const {return uiController.get();}


private:
    std::string localName;          // player username
    int localId = -1;               // player id
    std::string localLobbyId;       // connected lobbyId
    std::string localLobbyName;
    std::string localAvatar = "avatar_0_100.png";
    std::string usedServerAddress;
    int usedServerPort;
    std::unique_ptr<UiController> uiController;
    std::unique_ptr<NetworkClient> networkClient;

    std::filesystem::path assetsPath;
    bool started = false;
};