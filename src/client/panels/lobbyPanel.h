#pragma once

#include "panel.h"
#include <memory>
#include <vector>
#include <map>
#include "common/playerInfo.h"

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

    // Called by MessageHandler
    void onPlayerListUpdate(const std::vector<rummikub::common::PlayerInfo>& players, 
                           int hostId);
    void onSettingsUpdate(int rounds, int timerLength, bool extremeMode);
    void onReadyStatusUpdate(const std::map<int, bool>& playerReadyStatus);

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
    int focusedSettingField = -1;  // 0=rounds, 1=timer, 2=extreme (-1=none)
    int hoveredSettingField = -1;  // Track hovering separately from focus
    sf::FloatRect settingsContainerRect;
    sf::FloatRect roundsFieldSquare;
    sf::FloatRect timerFieldSquare;
    sf::FloatRect extremeToggleSquare;

    // Player list (Features 2 & 3)
    std::vector<rummikub::common::PlayerInfo> currentPlayers;
    std::map<int, bool> playerReadyStatus;
    sf::FloatRect playerListContainerRect;
    std::vector<sf::FloatRect> readyButtonRects;

    // Timing
    float timeCursor = 0.f;
    bool showCursor = true;

    // Helper functions
    void drawSettingsPanel(sf::RenderWindow& window);
    void drawPlayerList(sf::RenderWindow& window);
    void handleSettingsInput(const sf::Event& event, sf::RenderWindow& window);
    void handlePlayerListInteraction(const sf::Event& event, sf::RenderWindow& window);
    void updateMouseHover(sf::RenderWindow& window);
    void sendSettingsUpdate();
    void sendReadyStatusUpdate(bool isReady);
};
