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
    struct ReconnectInfo {
        bool disconnected = false;
        bool wasInGame = false;
        std::string address;
        int port;
        int playerId = -1;
        std::string lobbyId;
        std::string playerName;
        std::string avatar;
    };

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

    void setLocalAvatar(const std::string& avatar);
    const std::string& getLocalAvatar() const;

    void setUsedServerAddress(const std::string& address);
    const std::string& getUsedServerAddress() const;

    void setUsedServerPort(const int& port);
    const int& getUsedServerPort() const;

    UiController* getUiController() const {return uiController.get();}

    void updateReconnectInfo(bool inGame);
    void clearReconnectInfo();
    bool hasReconnectInfo() const {return reconnectInfo.disconnected;}
    const ReconnectInfo& getReconnectInfo() const {return reconnectInfo;}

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

    ReconnectInfo reconnectInfo;

    void loadReconnectInfo();
    void saveReconnectInfo() const;
    std::filesystem::path reconnectInfoPath() const;

    std::filesystem::path assetsPath;
    bool started = false;
};