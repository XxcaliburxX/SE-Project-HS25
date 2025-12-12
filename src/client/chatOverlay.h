#pragma once

#include <deque>
#include <string>
#include <chrono>
#include <SFML/Graphics.hpp>

class UiController;
class NetworkClient;

/**
* @file chatOverlay.h
* @brief Header file for the ChatOverlay class
*/

/**
* @class ChatOverlay
* @brief Represents the chat overlay in the UI
*/
class ChatOverlay {
public:
    /**
    * @struct ChatMessage
    * @brief Represents a chat message
    */
    struct ChatMessage {
        std::string sender;
        std::string text;
        bool self = false;
        std::chrono::system_clock::time_point timestamp;
    };

    /**
    * @brief Constructs a ChatOverlay object
    * @param ui Reference to the UI controller
    */
    explicit ChatOverlay(UiController& ui);

    /**
    * @brief Ticks the chat overlay state
    * @param dt Delta time since last tick
    */
    void tick(float dt);

    /**
    * @brief Draws the chat overlay when open
    * @param window The SFML render window
    * @param notiX The x position to draw the notification
    * @param notiY The y position to draw the notification
    */
    void draw(sf::RenderWindow& window, float notiX, float notiY);

    /**
    * @brief Handles an SFML event for the chat overlay
    * @param event The SFML event to handle
    * @param window The SFML render window
    */
    void handle_event(const sf::Event& event, sf::RenderWindow& window);

    /**
    * @brief Appends a chat message to the chat history
    * @param sender The sender of the message
    * @param text The text of the message
    * @param self Whether the message was sent by the local user
    */
    void appendMessage(const std::string& sender, const std::string& text, bool self);

    /**
    * @brief Sends a chat message to the server
    * @param text The text of the message to send
    */
    void sendChatMessage(const std::string& text);

    /// @brief Toggles the chat overlay open or closed
    void toggleOpen();

    /**
    * @brief Sets the chat overlay open or closed
    * @param open True to open the chat overlay, false to close it
    */
    void setOpen(bool open);

    /**
    * @brief Checks if the chat overlay is open or has unread messages
    * @return True if the chat overlay is open, false otherwise
    */
    bool isOpen() const { return chatOpen; }

    /**
    * @brief Checks if there are unread messages
    * @return True if there are unread messages, false otherwise
    */
    bool hasUnread() const { return chatHasUnread; }

    /// @brief Clears the unread message indicator
    void clearUnread() { chatHasUnread = false; }

private:
    UiController& uiController;

    bool chatOpen = false;
    bool chatInputActive = false;
    bool chatHasUnread = false;

    std::string chatInputText;
    std::deque<ChatMessage> chatMessages;
    std::size_t maxChatMessages = 128;

    float chatTimeCursor = 0.f;
    bool chatShowCursor = true;

    /**
    * @brief Draws the chat overlay when open
    * @param window The SFML render window
    */
    void drawChat(sf::RenderWindow& window);

    /**
    * @brief Draws the chat notification icon
    * @param window The SFML render window
    * @param notiX The x position to draw the notification
    * @param notiY The y position to draw the notification
    */
    void drawNotification(sf::RenderWindow& window, float notiX, float notiY);
};