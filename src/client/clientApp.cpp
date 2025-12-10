#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>
#include "clientApp.h"
#include "uiController.h"
#include "networkClient.h"

static constexpr int RECONNECT_WINDOW_SECONDS = 30;

ClientApp::ClientApp(const std::filesystem::path& assetsPath) : assetsPath(assetsPath) {}

ClientApp::~ClientApp() {
    stop();
}

// start app, create ui controller and network client, run main ui loop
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

void ClientApp::setLocalName(const std::string& name) {
    localName = name;
}

const std::string& ClientApp::getLocalName() const {
    return localName;
}

void ClientApp::setLocalId(int id) {
    localId = id;
}

int ClientApp::getLocalId() const {
    return localId;
}

void ClientApp::setLocalLobbyId(const std::string& id) {
    localLobbyId = id;
}

const std::string& ClientApp::getLocalLobbyId() const {
    return localLobbyId;
}

void ClientApp::setLocalLobbyName(const std::string& name) {
    localLobbyName = name;
}

const std::string& ClientApp::getLocalLobbyName() const {
    return localLobbyName;
}

void ClientApp::setLocalAvatar(const std::string& avatar) {
    localAvatar = avatar;
}

const std::string& ClientApp::getLocalAvatar() const {
    return localAvatar;
}

void ClientApp::setUsedServerAddress(const std::string& address) {
    usedServerAddress = address;
}

const std::string& ClientApp::getUsedServerAddress() const {
    return usedServerAddress;
}

void ClientApp::setUsedServerPort(const int& port) {
    usedServerPort = port;
}

const int& ClientApp::getUsedServerPort() const {
    return usedServerPort;
}