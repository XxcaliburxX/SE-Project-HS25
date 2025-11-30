#pragma once

#include "panel.h"
#include <memory>
#include <map>
#include <vector>

#include "client/panels/button.h"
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

    // Settings (existing)
    int settingsRounds = 3;
    int settingsTimerLength = 60;
    bool settingsExtremeMode = false;

    // Settings UI state (existing)
    int focusedSettingField = -1; // 0=rounds, 1=timer, 2=extreme (-1=none)
    int hoveredSettingField = -1;
    sf::FloatRect settingsContainerRect;
    sf::FloatRect roundsFieldSquare;
    sf::FloatRect timerFieldSquare;
    sf::FloatRect extremeToggleSquare;

    // Player list (existing)
    std::vector<rummikub::common::PlayerInfo> currentPlayers;
    std::map<int, bool> playerReadyStatus;
    sf::FloatRect playerListContainerRect;
    std::vector<sf::FloatRect> readyButtonRects;

    // Timing (existing)
    float timeCursor = 0.f;
    bool showCursor = true;

    // FEATURE 1: Back button (new)
    std::unique_ptr<Button> backButton;
    std::unique_ptr<Button> startButton;

    // Helper functions (existing)
    void drawSettingsPanel(sf::RenderWindow& window);
    void drawPlayerList(sf::RenderWindow& window);
    void handleSettingsInput(const sf::Event& event, sf::RenderWindow& window);
    void handlePlayerListInteraction(const sf::Event& event, sf::RenderWindow& window);
    void updateMouseHover(sf::RenderWindow& window);

    void sendSettingsUpdate();
    void sendReadyStatusUpdate(bool isReady);

    // FEATURE 1: Back button logic (new)
    void handleBackButtonLogic();

    void handleStartButtonLogic();
};
