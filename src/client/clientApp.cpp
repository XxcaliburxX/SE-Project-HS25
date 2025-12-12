#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>
#include "clientApp.h"
#include "uiController.h"
#include "networkClient.h"

static constexpr int RECONNECT_WINDOW_SECONDS = 30;

/**
* @file clientApp.cpp
* @brief Implementation of the ClientApp class responsible for managing the client application.
*/

/**
* @brief Constructs a ClientApp object
* @param assetsPath The path to the assets directory
*/
ClientApp::ClientApp(const std::filesystem::path& assetsPath) : assetsPath(assetsPath) {}

/// @brief Destructs the ClientApp object
ClientApp::~ClientApp() {
    stop();
}

// start app, create ui controller and network client, run main ui loop
/**
* @brief Starts the client application
* @param noSound Boolean flag to disable sound effects and music
* @return Integer status code (0 for success)
*/
int ClientApp::start(bool noSound) {
    if (started) return 0;
    started = true;

    uiController = std::make_unique<UiController>(assetsPath, this);

    if(noSound){
        uiController->soundManager.setGlobalSoundEffects(false);
        uiController->soundManager.setGlobalMusicON(false);
    }

    networkClient = std::make_unique<NetworkClient>(this);

    uiController->setNetworkClient(networkClient.get());

    // run main ui loop
    uiController->loop();

    stop();

    return 0;
}

// stop app and cleanup
/// @brief Disconnect from server and stop listener thread
void ClientApp::stop() {
    if (!started) return;
    started = false;

    // disconnect and stop listener thread
    if (networkClient)  {
        networkClient->disconnectServer();
        networkClient.reset();
    }

    if (uiController) {
        uiController.reset();
    }
}

/**
* @brief Sets the local player's name
* @param name The name to set
*/
void ClientApp::setLocalName(const std::string& name) {
    localName = name;
}

/// @brief Gets the local player's name
const std::string& ClientApp::getLocalName() const {
    return localName;
}

/**
* @brief Sets the local player's ID
* @param id The ID to set
*/
void ClientApp::setLocalId(int id) {
    localId = id;
}

/// @brief Gets the local player's ID
int ClientApp::getLocalId() const {
    return localId;
}

/**
* @brief Sets the local lobby ID
* @param id The lobby ID to set
*/
void ClientApp::setLocalLobbyId(const std::string& id) {
    localLobbyId = id;
}

/// @brief Gets the local lobby ID
const std::string& ClientApp::getLocalLobbyId() const {
    return localLobbyId;
}

/**
* @brief Sets the local lobby name
* @param name The lobby name to set
*/
void ClientApp::setLocalLobbyName(const std::string& name) {
    localLobbyName = name;
}

/// @brief Gets the local lobby name
const std::string& ClientApp::getLocalLobbyName() const {
    return localLobbyName;
}

/**
* @brief Sets the local player's avatar
* @param avatar The avatar to set
*/
void ClientApp::setLocalAvatar(const std::string& avatar) {
    localAvatar = avatar;
}

/// @brief Gets the local player's avatar
const std::string& ClientApp::getLocalAvatar() const {
    return localAvatar;
}

/**
* @brief Sets the server address used for connection
* @param address The server address to set
*/
void ClientApp::setUsedServerAddress(const std::string& address) {
    usedServerAddress = address;
}

/// @brief Gets the server address used for connection
const std::string& ClientApp::getUsedServerAddress() const {
    return usedServerAddress;
}

/**
* @brief Sets the server port used for connection
* @param port The server port to set
*/
void ClientApp::setUsedServerPort(const int& port) {
    usedServerPort = port;
}

/// @brief Gets the server port used for connection
const int& ClientApp::getUsedServerPort() const {
    return usedServerPort;
}