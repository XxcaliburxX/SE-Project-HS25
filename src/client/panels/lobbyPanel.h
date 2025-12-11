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
    void onReadyUpBroadcast(); // for players

    // Leaderboard data structure
    struct LeaderboardEntry {
        int playerId;
        std::string playerName;
        std::vector<int> roundScores;  // Score for each round
        int totalScore;
    };

    std::vector<LeaderboardEntry> leaderboardData;
    int numRounds = 3;  // Will be set from settings

    // Helper functions
    void handleLeaderboardButtonLogic();
    void onLeaderboardBroadcast(const std::vector<LeaderboardEntry>& entries);
    void drawLeaderboardOverlay(sf::RenderWindow& window);

    void onRoundEnded(int roundNumber);
    void onGameEnded();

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

    /////////////// LEADERBOARD FEATURE ///////////////
    // Leaderboard button and overlay
    std::unique_ptr<Button> leaderboardButton;
    bool showLeaderboard = false;
    bool leaderboardRequested = false;

    

    
    /////////////////////////////////////////////////

    // Buttons
    std::unique_ptr<Button> backButton;
    std::unique_ptr<Button> startButton;
    std::unique_ptr<Button> readyUpButton; //for host
    std::unique_ptr<Button> addBotButton; //for host
    std::unique_ptr<Button> readyButton; //for players
    std::unique_ptr<Button> chatButton; //for players
   // std::unique_ptr<Button> readyButton;
    bool isLocalPlayerReady = false;
    
    std::string lobbyName;  // Store lobby display name



    // Helper functions (existing)
    void drawSettingsPanel(sf::RenderWindow& window);
    void drawPlayerList(sf::RenderWindow& window);

    void sendSettingsUpdate();
    void sendReadyStatusUpdate(bool isReady);

    // Button logics 
    void handleBackButtonLogic();

    void handleStartButtonLogic();

    void handleAddBotButtonLogic(); //for host

    void handleReadyUpButtonLogic(); // for host

    void handleReadyButtonLogic(); // for players
    

    // trying to add animations
    // Ready status animation state
    struct ReadyAnimState {
        float timer = 0.f;      // seconds since animation started
        bool active = false;    // whether animation is running
        ReadyAnimState() : timer(0.f), active(false) {}
    };

    std::map<int, ReadyAnimState> readyAnimations; // key: playerId

    // Track previous players to detect joins/leaves -> for Soundeffects
    std::vector<rummikub::common::PlayerInfo> previousPlayers;

    struct RoundIndicatorBox {
        sf::Vector2f position;
        sf::Vector2f size;
    };

    RoundIndicatorBox roundIndicator;
    int  currentRound = 0;
    bool gameEnded = false;

    void drawRoundIndicator(sf::RenderWindow& window);
};
