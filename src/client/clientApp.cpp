#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>
#include "clientApp.h"
#include "uiController.h"
#include "networkClient.h"

ClientApp::ClientApp(const std::filesystem::path& assetsPath) : assetsPath(assetsPath) {}

ClientApp::~ClientApp() {
    stop();
}

// start app, create ui controller and network client, run main ui loop
int ClientApp::start(bool noSound) {
    if (started) return 0;
    started = true;

    loadReconnectInfo();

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

std::filesystem::path ClientApp::reconnectInfoPath() const {
    return assetsPath / "reconnect_session.json";
}

void ClientApp::loadReconnectInfo() {
    reconnectInfo = ReconnectInfo{};

    auto path = reconnectInfoPath();

    if (!std::filesystem::exists(path)) {
        std::cout << "Reconnect info path does not exist" << std::endl;
        return;
    }

    std::ifstream in(path);
    nlohmann::json j;
    in >> j;

    reconnectInfo.disconnected = j.value("disconnected", false);
    reconnectInfo.wasInGame = j.value("wasInGame", false);
    reconnectInfo.address = j.value("address", std::string(""));
    reconnectInfo.port = j.value("port", -1);
    reconnectInfo.playerId = j.value("playerId", -1);
    reconnectInfo.lobbyId = j.value("lobbyId", std::string(""));
    reconnectInfo.playerName = j.value("playerName", std::string(""));
    reconnectInfo.avatar = j.value("avatar", std::string(""));
}

void ClientApp::saveReconnectInfo() const {
    auto path = reconnectInfoPath();

    nlohmann::json j;
    j["disconnected"] = reconnectInfo.disconnected;
    j["wasInGame"] = reconnectInfo.wasInGame;
    j["address"] = reconnectInfo.address;
    j["port"] = reconnectInfo.port;
    j["playerId"] = reconnectInfo.playerId;
    j["lobbyId"] = reconnectInfo.lobbyId;
    j["playerName"] = reconnectInfo.playerName;
    j["avatar"] = reconnectInfo.avatar;

    std::ofstream out(path);
    out << j.dump(2);
}

void ClientApp::updateReconnectInfo(bool inGame) {
    if (localId < 0 || localLobbyId.empty()) {
        reconnectInfo = ReconnectInfo{};
        saveReconnectInfo();
        return;
    }

    reconnectInfo.disconnected = true;
    reconnectInfo.wasInGame = inGame;
    reconnectInfo.address = usedServerAddress;
    reconnectInfo.port = usedServerPort;
    reconnectInfo.playerId = localId;
    reconnectInfo.lobbyId = localLobbyId;
    reconnectInfo.playerName = localName;
    reconnectInfo.avatar = localAvatar;

    saveReconnectInfo();
}

void ClientApp::clearReconnectInfo() {
    reconnectInfo = ReconnectInfo{};
    saveReconnectInfo();
}