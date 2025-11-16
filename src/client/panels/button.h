#pragma once
#include "client/uiController.h"
#include <client/panels/guiElement.h>
#include <SFML/System/Vector2.hpp>

class Button: public GuiElement{
    private:
        int x, y, width, height;
        sf::Vector2f scale;
        std::optional<sf::Sprite> buttonSprite;
        std::string label;
        std::string font;
        int fontSize;
        int soundid;
        int imageid;
        UiController& uiController;
        std::function<void()> onClick;

        bool mouseHovered = false;
        float hoverState = 0.f;
        float hoverSpeed = 8.f;
    public:
        Button(int x, int y, int width, int height, sf::Vector2f scale, std::string imageName, std::string soundName, std::string label, std::function<void()> onClick, UiController& uiController, int fontSize = 70);
        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
};