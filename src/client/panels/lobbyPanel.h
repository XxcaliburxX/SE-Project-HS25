#pragma once

#include "panel.h"
#include <memory>
#include <vector>
#include "common/playerInfo.h"

// ToDo: the "include" above were from chatgpt, check if any are actually needed
// I cleaned the code and made it presentable with AI tools.

// Feature 1 refers to the settings functionality in the lobby panel.

class UiController;

class LobbyPanel : public Panel {
public:
    explicit LobbyPanel(UiController& uiController);
    ~LobbyPanel() override = default;

    void on_enter() override;
    void on_exit() override;
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    // Called by MessageHandler when receiving BROADCASTPLAYERS
    void onPlayerListUpdate(const std::vector<rummikub::common::PlayerInfo>& players, 
                           int hostId);
    
    // Called by MessageHandler when receiving BROADCASTSETTINGS
    void onSettingsUpdate(int rounds, int timerLength, bool extremeMode);

    // Called by MessageHandler when receiving BROADCASTREADYSTATUS
    void onReadyStatusUpdate(const std::vector<std::pair<int, bool>>& playerReadyStatus);

private:
    // Lobby state
    std::string lobbyId;
    std::string localPlayerName;
    int localPlayerId = -1;
    int hostId = -1;
    bool isHost = false;

    // Settings (Feature 1)
    int settingsRounds = 3;
    int settingsTimerLength = 60;
    bool settingsExtremeMode = false;

    // Settings UI state (Feature 1)
    int focusedSettingField = -1;  // 0=rounds, 1=timer, 2=extreme
    sf::FloatRect settingsContainerRect;
    sf::FloatRect roundsFieldSquare;
    sf::FloatRect timerFieldSquare;
    sf::FloatRect extremeToggleSquare;

    // Timing
    float timeCursor = 0.f;
    bool showCursor = true;

    // Helper functions for Feature 1
    void drawSettingsPanel(sf::RenderWindow& window);
    void handleSettingsInput(const sf::Event& event, sf::RenderWindow& window);
    void sendSettingsUpdate();
};
