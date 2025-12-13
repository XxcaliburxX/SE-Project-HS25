#pragma once

#include "panel.h"
#include <memory>
#include <map>
#include <vector>

#include "client/panels/button.h"
#include "common/playerInfo.h"

/**
* @file lobbyPanel.h
* @brief Header file for the LobbyPanel class
*/


class UiController;

/**
* @class LobbyPanel
* @brief Represents the lobby panel in the UI
*/
class LobbyPanel : public Panel {
public:
    /// @brief Constructs a LobbyPanel object
    /// @param uiController Reference to the UiController managing the UI
    explicit LobbyPanel(UiController& uiController);

    /// @brief Destructs the LobbyPanel object
    ~LobbyPanel() override = default;

    /// @brief Panel lifecycle methods
    void on_enter() override;

    /// @brief Called when exiting the lobby panel
    void on_exit() override;

    /// @brief Updates the lobby panel state
    void tick() override;

    /**
    * @brief Draws the lobby panel
    * @param window The SFML render window
    */
    void draw(sf::RenderWindow& window) override;

    /**
    * @brief Handles input events for the lobby panel
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    // Called by MessageHandler
    /**
    * @brief Called when the player list is updated from the server
    * @param players The updated list of players
    * @param hostId The ID of the host player
    */
    void onPlayerListUpdate(const std::vector<rummikub::common::PlayerInfo>& players,
                            int hostId);

    /**
    * @brief Called when the lobby settings are updated from the server
    * @param rounds The number of rounds
    * @param timerLength The timer length per turn
    * @param extremeMode Whether extreme mode is enabled
    */
    void onSettingsUpdate(int rounds, int timerLength, bool extremeMode);

    /**
    * @brief Called when the ready status of players is updated from the server
    * @param playerReadyStatus A map of player IDs to their ready status
    */
    void onReadyStatusUpdate(const std::map<int, bool>& playerReadyStatus);

    /// @brief Handles the ready up broadcast
    void onReadyUpBroadcast(); // for players

    // Leaderboard data structure
    /**
    * @struct LeaderboardEntry
    * @brief Represents a single entry in the leaderboard
    */
    struct LeaderboardEntry {
        int playerId;
        std::string playerName;
        std::vector<int> roundScores;  // Score for each round
        int totalScore;
    };

    std::vector<LeaderboardEntry> leaderboardData;
    int numRounds = 3;  // Will be set from settings

    // Helper functions
    /// @brief Logic for when the leaderboard button is pressed
    void handleLeaderboardButtonLogic();

    /**
    * @brief Called when a leaderboard broadcast is received from the server
    * @param entries The leaderboard entries
    */
    void onLeaderboardBroadcast(const std::vector<LeaderboardEntry>& entries);
    
    /**
    * @brief Creates/Draws the leaderboard overlay
    * @param window The SFML render window
    */
    void drawLeaderboardOverlay(sf::RenderWindow& window);

    void onRoundEnded(int roundNumber);
    void onGameEnded();

    bool getExtreme() const {
        return  settingsExtremeMode;
    }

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
        // Settings container rectangle (replaces circle)
    sf::FloatRect settingsBackgroundRect;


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
    /**
    * @brief Draws the settings panel
    * @param window The SFML render window
    */
    void drawSettingsPanel(sf::RenderWindow& window);

    /**
    * @brief Draws the player list
    * @param window The SFML render window
    */
    void drawPlayerList(sf::RenderWindow& window);

    /**
    * @brief Handles input for the settings fields
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    void handleSettingsInput(const sf::Event& event, sf::RenderWindow& window);

    /**
    * @brief Handles interaction with the player list
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    void handlePlayerListInteraction(const sf::Event& event, sf::RenderWindow& window);

    /**
    * @brief Updates mouse hover states for interactive elements
    * @param window The SFML render window
    */
    void updateMouseHover(sf::RenderWindow& window);

    /// @brief Sends updated settings to the server
    void sendSettingsUpdate();

    /**
    * @brief Sends updated ready status to the server
    * @param isReady The new ready status of the local player
    */
    void sendReadyStatusUpdate(bool isReady);

    // Button logics 

    /// @brief Handles back button logic
    void handleBackButtonLogic();

    /// @brief Handles start button logic
    void handleStartButtonLogic();

    /// @brief Handles add bot button logic
    void handleAddBotButtonLogic();

    /// @brief Handles ready up button logic
    void handleReadyUpButtonLogic(); // for host

    /// @brief Handles ready button logic
    void handleReadyButtonLogic(); // for players
    

    // trying to add animations
    // Ready status animation state
    /**
    * @struct ReadyAnimState
    * @brief Represents the state of a ready status animation
    */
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
