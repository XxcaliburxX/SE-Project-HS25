#include "client/chatOverlay.h"
#include "client/uiController.h"
#include "client/networkClient.h"
#include "client/clientApp.h"
#include "common/message.h"

using rummikub::common::Message;

/// @file chatOverlay.cpp
/// @brief Implementation of the ChatOverlay class

/**
* @class ChatOverlay
* @brief Represents the chat overlay in the UI
*/
ChatOverlay::ChatOverlay(UiController& ui)
    : uiController(ui) {}

/**
* @brief Ticks the chat overlay state
* @param dt Delta time since last tick
* Handles cursor blinking
*/
void ChatOverlay::tick(float dt) {
    chatTimeCursor += dt;
    if (chatTimeCursor > 0.5f) {
        chatShowCursor = !chatShowCursor;
        chatTimeCursor = 0.f;
    }
}

/// @brief Toggles the chat overlay open or closed
void ChatOverlay::toggleOpen() {
    chatOpen = !chatOpen;
    chatInputActive = chatOpen;

    if (chatOpen) {
        chatHasUnread = false;
    }
}

/**
* @brief Sets the chat overlay open or closed
* @param open True to open the chat overlay, false to close it
*/
void ChatOverlay::setOpen(bool open) {
    chatOpen = open;
    chatInputActive = open;
    if (open) chatHasUnread = false;
}

/**
* @brief Sends a chat message to the server
* @param text The text of the message to send
* Sends a chat message to the server and handles notifications
*/
void ChatOverlay::sendChatMessage(const std::string& text) {
    if (text.empty()) return;

    NetworkClient* nc = uiController.getNetworkClient();

    if (!nc) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("No network client available");
        return;
    }

    if (!nc->isConnected()) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification("Not connected to server");
        return;
    }

    Message msg;
    msg.type = rummikub::common::MessageType::SENDCHATMESSAGE;
    msg.payload = nlohmann::json::object();
    msg.payload["lobbyId"] = uiController.getClientApp()->getLocalLobbyId();
    msg.payload["text"] = text;

    try {
        bool success = nc->sendMessage(msg);

        if (success) {
            appendMessage("You", text, true);
        } else {
            uiController.setNotificationColor(sf::Color::Red);
            uiController.displayNotification("Failed to send chat message");
        }
    } catch (const std::exception& e) {
        uiController.setNotificationColor(sf::Color::Red);
        uiController.displayNotification(std::string("Sending failed: ") + e.what());
    }
}

/**
* @brief Appends a chat message to the chat history
* @param sender The sender of the message
* @param text The text of the message
* @param self Whether the message was sent by the local user
* Sends messages to the chat history and handles notifications
*/
void ChatOverlay::appendMessage(const std::string& sender, const std::string& text, bool self) {
    if (text.empty()) return;

    ChatMessage cm;
    cm.sender = sender;
    cm.text   = text;
    cm.self   = self;
    cm.timestamp = std::chrono::system_clock::now();

    chatMessages.push_back(std::move(cm));

    if (chatMessages.size() > maxChatMessages) {
        chatMessages.pop_front();
    }

    if (!chatOpen && !self) {
        chatHasUnread = true;
        uiController.soundManager.play(
            uiController.soundManager.getIdFromFilename("notificationSound.mp3")
        );
    } else {
        uiController.soundManager.play(
            uiController.soundManager.getIdFromFilename("ui-click.mp3")
        );
    }
}

/**
* @brief Draws the chat overlay when open
* @param window The SFML render window
*/
void ChatOverlay::drawChat(sf::RenderWindow& window) {
    if (!chatOpen) return;

    sf::RectangleShape darken(sf::Vector2f(1920.f, 1080.f));
    darken.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(darken);

    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    if (!font) return;

    sf::FloatRect bgRec;

    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("settingsWindow.png"))) {
        sf::Sprite sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        sprite.setOrigin({textureX / 2, textureY / 2});

        sprite.setPosition(sf::Vector2f(static_cast<float>(960), static_cast<float>(540)));

        float scale = 0.8f;

        sprite.setScale({scale, scale});

        window.draw(sprite);

        sf::Vector2f bgSize(textureX * scale, textureY * scale);

        bgRec = sf::FloatRect(sprite.getPosition() - sf::Vector2f(bgSize.x / 2, bgSize.y / 2), bgSize);
    }

    const sf::Color darkBrown(74, 36, 22);
    const sf::Color goldNormal(254, 189, 59);
    const sf::Color goldFocused(255, 209, 63);
    const sf::Color creamNormal(254, 233, 198);
    const sf::Color creamFocused(255, 255, 219);

    sf::Text title(*font);
    title.setString("CHAT");
    title.setCharacterSize(60);
    title.setFillColor(darkBrown);
    title.setOutlineColor(sf::Color::White);
    title.setOutlineThickness(4.f);

    sf::FloatRect textBounds = title.getLocalBounds();
    float titleX = bgRec.position.x + bgRec.size.x / 2.f - (textBounds.position.x + textBounds.size.x / 2.f);
    float titleY = bgRec.position.y + 110.f;
    title.setPosition({titleX, titleY});
    window.draw(title);

    if (!chatOpen) return;

    const float fieldHeight = 50.f;
    const float fieldMarginX = 60.f;
    const float fieldMarginBottom = 40.f;

    sf::FloatRect inputFieldSquare({bgRec.position.x + fieldMarginX + 60.f,
        bgRec.position.y + bgRec.size.y - fieldMarginBottom - fieldHeight - 80.f},
        {bgRec.size.x - 2.f * fieldMarginX - 120.f, fieldHeight});

    const float chatTop    = bgRec.position.y + 190.f;
    const float chatBottom = inputFieldSquare.position.y - 10.f;
    const float lineHeight = 37.f;

    auto maxLines = static_cast<std::size_t>((chatBottom - chatTop) / lineHeight);

    // chat history wrapper
    auto wrapText = [&](const std::string& s, float maxWidth, const sf::Font& f, unsigned int charSize) {
        std::vector<std::string> lines;

        if (s.empty()) {
            lines.emplace_back("");
            return lines;
        }

        sf::Text measure(f, "", charSize);

        std::istringstream iss(s);
        std::string word;
        std::string current;

        while (iss >> word) {
            std::string candidate = current.empty() ? word : current + " " + word;
            measure.setString(candidate);
            float width = measure.getLocalBounds().size.x;

            if (width <= maxWidth) {
                current = candidate;
            } else {
                if (!current.empty()) {
                    lines.push_back(current);
                    current.clear();
                }

                // if word too long, split it
                measure.setString(word);
                if (measure.getLocalBounds().size.x <= maxWidth) {
                    current = word;
                } else {
                    std::string chunk;
                    for (char c : word) {
                        std::string currChunk = chunk + c;
                        measure.setString(currChunk);

                        if (measure.getLocalBounds().size.x <= maxWidth) {
                            chunk = currChunk;
                        } else {
                            if (!chunk.empty()) {
                                lines.push_back(chunk);
                            }
                            chunk = std::string(1, c);
                        }
                    }
                    if (!chunk.empty()) {
                        current = chunk;
                    }
                }
            }
        }

        if (!current.empty()) {
        lines.push_back(current);
        }

        return lines;
    };

    struct VisualLine {
        std::string text;
        bool self;
    };

    std::vector<VisualLine> visualLines;

    float chatTextX      = bgRec.position.x + 130.f;
    float chatTextMaxX   = bgRec.position.x + bgRec.size.x - 120.f;
    float chatTextWidth = chatTextMaxX - chatTextX;

    for (const ChatMessage& cm : chatMessages) {
        std::string fullLine = cm.sender.empty()
            ? cm.text
            : (cm.sender + ": " + cm.text);

        auto wrapped = wrapText(fullLine, chatTextWidth, *font, 35);

        for (const std::string& l : wrapped) {
            visualLines.push_back({l, cm.self});
        }
    }

    std::size_t totalLines = visualLines.size();
    std::size_t startIndex = (totalLines > maxLines) ? (totalLines - maxLines) : 0;

    float lineY = chatTop;

    for (std::size_t i = startIndex; i < totalLines; i++) {
        const auto& currLine = visualLines[i];

        sf::Text chatTxt(*font);
        chatTxt.setString(currLine.text);
        chatTxt.setCharacterSize(35);
        chatTxt.setPosition({chatTextX, lineY});

        if (currLine.self) {
            chatTxt.setFillColor(sf::Color::Cyan);
        } else {
            chatTxt.setFillColor(sf::Color::White);
        }

        chatTxt.setOutlineColor(sf::Color::Black);
        chatTxt.setOutlineThickness(2.f);
        window.draw(chatTxt);

        lineY += lineHeight;
        if (lineY > chatBottom) break;
    }



    auto roundedRectangle = [&](const sf::FloatRect& rec, sf::Color fillColor, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size = rec.size;
        float px = position.x;
        float py = position.y;
        float w = size.x;
        float h = size.y;
        float radius = h / 2.f;

        // corners
        sf::CircleShape tl(radius); tl.setFillColor(fillColor); tl.setPosition(sf::Vector2f(px, py)); window.draw(tl);
        sf::CircleShape tr(radius); tr.setFillColor(fillColor); tr.setPosition(sf::Vector2f(px + w - 2 * radius, py)); window.draw(tr);
        sf::CircleShape bl(radius); bl.setFillColor(fillColor); bl.setPosition(sf::Vector2f(px, py + h - 2 * radius)); window.draw(bl);
        sf::CircleShape br(radius); br.setFillColor(fillColor); br.setPosition(sf::Vector2f(px + w - 2 * radius, py + h - 2 * radius)); window.draw(br);

        // sides
        sf::RectangleShape topRect(sf::Vector2f(w - 2 * radius, 2 * radius));    topRect.setFillColor(fillColor); topRect.setPosition(sf::Vector2f(px + radius, py)); window.draw(topRect);
        sf::RectangleShape bottomRect(sf::Vector2f(w - 2 * radius, 2 * radius)); bottomRect.setFillColor(fillColor); bottomRect.setPosition(sf::Vector2f(px + radius, py + h - 2 * radius)); window.draw(bottomRect);
        sf::RectangleShape leftRect(sf::Vector2f(2 * radius, h - 2 * radius));   leftRect.setFillColor(fillColor); leftRect.setPosition(sf::Vector2f(px, py + radius)); window.draw(leftRect);
        sf::RectangleShape rightRect(sf::Vector2f(2 * radius, h - 2 * radius));  rightRect.setFillColor(fillColor); rightRect.setPosition(sf::Vector2f(px + w - 2 * radius, py + radius)); window.draw(rightRect);
    };

    auto drawChatField = [&](const sf::FloatRect& rec, const std::string& value, bool focused) {
        sf::Vector2f position = rec.position;
        sf::Vector2f size     = rec.size;
        float px = position.x;
        float py = position.y;
        float w = size.x;
        float h = size.y;

        float padding = 6.f;

        roundedRectangle(sf::FloatRect({px, py}, {w, h}), darkBrown, focused);

        roundedRectangle(sf::FloatRect({px + padding, py + padding},
            {w - 2 * padding, h - 2 * padding}), focused ? goldFocused : goldNormal, focused);

        roundedRectangle(sf::FloatRect({px + 2 * padding, py + 2 * padding},
            {w - 4 * padding, h - 4 * padding}), focused ? creamFocused : creamNormal, focused);

        std::string base = value;
        if (focused && chatShowCursor) {
            base.push_back('|');
        }

        sf::Text txt(*font);
        txt.setCharacterSize(24);

        if (base.empty() && !focused) {
            txt.setString("Type a message...");
            txt.setFillColor(sf::Color(130, 130, 130));
            txt.setPosition(sf::Vector2f(px + 24.f, py + 8.f));
            window.draw(txt);
            return;
        }

        float inputLeft  = px + 24.f;
        float inputRight = px + w - 24.f;
        float inputWidth      = inputRight - inputLeft;

        std::string visible = base;
        txt.setString(visible);
        float fullWidth = txt.getLocalBounds().size.x;

        if (fullWidth > inputWidth) {
            std::string best;
            bool found = false;

            for (std::size_t i = 0; i < visible.size(); i++) {
                std::string candidate = visible.substr(i);
                txt.setString(candidate);
                float width = txt.getLocalBounds().size.x;

                if (width <= inputWidth) {
                    best = candidate;
                    found = true;
                    break;
                }
            }

            if (found) {
                visible = best;
            } else if (!visible.empty()) {
                visible = visible.substr(visible.size() - 1);
            }
        }

        txt.setString(visible);
        txt.setFillColor(sf::Color::Black);
        txt.setPosition(sf::Vector2f(inputLeft, py + 8.f));
        window.draw(txt);
    };

    drawChatField(inputFieldSquare, chatInputText, chatInputActive);
}

/**
* @brief Draws the chat notification icon
* @param window The SFML render window
* @param notiX The x position to draw the notification
* @param notiY The y position to draw the notification
* Adds a marker for unread messages
*/
void ChatOverlay::drawNotification(sf::RenderWindow& window, float notiX, float notiY) {
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("notiCircle.png"))) {
        sf::Sprite sprite(*texture);
        float textureX = static_cast<float>(texture->getSize().x);
        float textureY = static_cast<float>(texture->getSize().y);

        // set origin to middle of texture
        sprite.setOrigin({textureX / 2, textureY / 2});

        sprite.setPosition(sf::Vector2f(static_cast<float>(notiX), static_cast<float>(notiY)));

        float scale = 0.08f;

        sprite.setScale({scale, scale});

        window.draw(sprite);
    }
}

void ChatOverlay::draw(sf::RenderWindow& window, float notiX, float notiY) {
    if (chatHasUnread) {
        drawNotification(window, notiX, notiY);
    }

    drawChat(window);
}

/**
* @brief Handles an SFML event for the chat overlay
* @param event The SFML event to handle
* @param window The SFML render window
*/
void ChatOverlay::handle_event(const sf::Event& event, sf::RenderWindow& window) {
   if (event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Enter) {
                if (chatOpen && chatInputActive) {
                    if (!chatInputText.empty()) {
                        sendChatMessage(chatInputText);
                        chatInputText.clear();
                    }
                    return;
                }
            }


            if (key->code == sf::Keyboard::Key::Escape) {
                if (chatOpen) {
                    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));
                    chatOpen = false;
                    chatInputActive = false;
                }
                return;
            }

            if (key->code == sf::Keyboard::Key::Backspace && chatOpen && chatInputActive) {
                if (!chatInputText.empty()) {
                    chatInputText.pop_back();
                }
                return;
            }
        }
    }

    if (event.is<sf::Event::TextEntered>() && chatOpen && chatInputActive) {
        if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            uint32_t unicode = entered->unicode;

            if (unicode >= 32 && unicode != 127) {
                if (chatInputText.size() >= 200) {
                    uiController.setNotificationColor(sf::Color::Red);
                    uiController.displayNotification("Maximum text length is 200!");
                } else {
                    char c = static_cast<char>(unicode);
                    chatInputText.push_back(c);
                }
            }
        }
        return;
    }



    if (event.is<sf::Event::MouseButtonPressed>()) {
        if (const auto* key = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (key->button == sf::Mouse::Button::Left) {
                sf::View view = window.getView();
                sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                sf::Vector2f mousePos = window.mapPixelToCoords(pixelPos, view);

                if (chatOpen) {
                    sf::FloatRect bgRec;

                    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("settingsWindow.png"))) {
                        float textureX = static_cast<float>(texture->getSize().x);
                        float textureY = static_cast<float>(texture->getSize().y);

                        const float scale   = 0.8f;
                        const float centerX = 960.f;
                        const float centerY = 540.f;

                        sf::Vector2f bgSize(textureX * scale, textureY * scale);
                        sf::Vector2f topLeft(centerX - bgSize.x / 2.f, centerY - bgSize.y / 2.f);

                        bgRec = sf::FloatRect(topLeft, bgSize);

                        const float fieldHeight       = 50.f;
                        const float fieldMarginX      = 60.f;
                        const float fieldMarginBottom = 40.f;

                        sf::FloatRect inputFieldRec(sf::Vector2f(bgRec.position.x + fieldMarginX + 60.f,
                            bgRec.position.y + bgRec.size.y - fieldMarginBottom - fieldHeight - 80.f),
                            sf::Vector2f(bgRec.size.x - 2.f * fieldMarginX - 120.f, fieldHeight));

                        if (bgRec.contains(mousePos)) {
                            chatInputActive = inputFieldRec.contains(mousePos);
                        } else {
                            uiController.soundManager.play(uiController.soundManager.getIdFromFilename("ui-click.mp3"));
                            chatOpen = false;
                            chatInputActive = false;
                        }
                    }
                }
            }
        }
    }
}