#pragma once

#include "client/panels/panel.h"
#include "client/panels/button.h"
#include "common/playerInfo.h"
#include <vector>
#include <string>

/*Handles the pre-game lobby interface where players prepare for the game 
 and the host configures settings.
The LobbyPanel displays:
- List of players currently in the lobby with their ready status
- Lobby settings (rounds, timer duration, extreme mode toggle)
- Chat interface for player communication
- Leaderboard showing scores from previous rounds
- Host-specific controls (kick player, change settings, start game, notify ready)
- Player controls (toggle ready status, view leaderboard)

  This panel serves as the transition point between connection and active gameplay.
 */

class LobbyPanel : public Panel {
public: 
    
    LobbyPanel(UiController& uiController);

    ~LobbyPanel() override;

    void tick() override;

    void draw(sf::RenderWindow& window) override;
    
    // Handle user input events (mouse clicks, keyboard input)
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    void on_enter() override;

    void on_exit() override;

    void toggleHost();
    void toggleJoin();

private: 

    // ==================================
    // VISUAL STUFF
    // ========================================

    // When true, leaderboard takes priority in rendering
    bool leaderboardVisible = false;

    //Current scroll position for player list (for large lobbies)
    // Allows scrolling through player list if it exceeds available space
    float playerListScrollOffset = 0.0f;

    // Current scroll position for chat messages
    // Auto-scrolls to latest messages when new messages arrive
    float chatScrollOffset = 0.0f;

    // Track time for cursor blinking in chat input field
    float chatCursorBlinkTime = 0.0f;

    // Toggle for showing cursor in chat input field
    bool showChatCursor = true;

    // ==================================
    // LOBBY INFORMATION
    // ========================================

    // Unique identifier for the current lobby
    // Used for network communication with the server
    std::string lobbyId;

    // Display name of the lobby
    // Shown at the top of the lobby panel
    std::string lobbyName;

    // List of players currently in the lobby
    // Each contains: playerId, playerName, ready status, connection status
    std::vector<rummikub::common::PlayerInfo> players;

    // The player ID of the lobby host
    // Used to determine if current player has host privileges
    // ?????? std::string hostId;

    // Current player's ready status
    // True if player has clicked ready, false otherwise
    // Can be toggled by clicking the ready button
    bool localReady = false;

    // ==================================// ==================================
    // GAME SETTINGS (FOR HOST ONLY)
    // ========================================

    int settingsRound = 1;

    int settingsTimer = 60; // in seconds

    bool settingsExtremeMode = false;

    std::string roundInputField = "1";

    std::string timerInputField = "60";


    // ==================================// ==================================
    // CHAT SYSTEM
    // ========================================
    
    struct ChatMessage {
        std::string sender;           // Username of message sender
        std::string content;          // Message content
        long timestamp;               // UNIX timestamp when message was sent
    };

    // List of chat messages in chronological order
    // Most recent messages are at the end
    std::vector<ChatMessage> chatMessages;
    
    // Current text being typed in the chat input field
    // Cleared when message is sent
    std::string chatInputText;

    // Maximum characters allowed in a single chat message
    const int MAX_CHAT_MESSAGE_LENGTH = 256;

    // =================================
    // LEADERBOARD SYSTEM
    // ========================================

    struct LeaderboardEntry {
        std::string playerId;         // Unique player identifier
        std::string playerName;       // Player's username
        std::vector<int> roundScores; // List of scores from each round
        int totalScore = 0;           // Sum of all round scores
    };

    
    // List of leaderboard entries showing player scores
    // Sorted by total score (highest first)
    // Includes scores from all previous rounds in this lobby
    std::vector<LeaderboardEntry> leaderboardEntries;

    // ===================================================================
    // UI ELEMENTS (BUTTONS)
    // ========================================================================

    std::unique_ptr<Button> readyButton;


    std::unique_ptr<Button> startGameButton;


    std::unique_ptr<Button> leaderboardButton;

    std::unique_ptr<Button> closeLeaderboardButton;

    std::unique_ptr<Button> sendChatButton;

    std::unique_ptr<Button> leaveLobbyButton;

    std::unique_ptr<Button> notifyReadyButton;

    std::unique_ptr<Button> applySettingsButton;


    // ============================================================================
    // INPUT FIELD RECTANGLES
    // ============================================================================

    
    // Bounds of the round input field for host
    // Used for click detection and text input focus
    sf::FloatRect roundInputFieldBounds;


    // Bounds of the timer input field for host
    // Used for click detection and text input focus
    sf::FloatRect timerInputFieldBounds;

    // Bounds of the chat input field for all players
    // Used for click detection and text input focus
     
    sf::FloatRect chatInputFieldBounds;

    // Index of currently focused input field (-1 if none)
    // 0 = round field, 1 = timer field, 2 = chat field
    int focusedInputField = -1;


    // ==============
    // NETWORKS COMMS
};

