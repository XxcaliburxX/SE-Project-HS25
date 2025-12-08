#pragma once

#include <deque>
#include <string>
#include <chrono>
#include <SFML/Graphics.hpp>

class UiController;
class NetworkClient;

class ChatOverlay {
public:
    struct ChatMessage {
        std::string sender;
        std::string text;
        bool self = false;
        std::chrono::system_clock::time_point timestamp;
    };

    explicit ChatOverlay(UiController& ui);

    void tick(float dt);
    void draw(sf::RenderWindow& window, float notiX, float notiY);
    void handle_event(const sf::Event& event, sf::RenderWindow& window);

    void appendMessage(const std::string& sender, const std::string& text, bool self);
    void sendChatMessage(const std::string& text);

    void toggleOpen();
    void setOpen(bool open);
    bool isOpen() const { return chatOpen; }
    bool hasUnread() const { return chatHasUnread; }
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

    void drawChat(sf::RenderWindow& window);
    void drawNotification(sf::RenderWindow& window, float notiX, float notiY);
};