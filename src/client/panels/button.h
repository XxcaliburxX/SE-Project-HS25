#pragma once
#include "client/uiController.h"
#include <client/panels/guiElement.h>

class Button: public GuiElement{
    private:
        int x, y, width, height;
        int soundid;
        int imageid;
        UiController& uiController;
        std::function<void()> onClick;
    public:
        Button(int x, int y, int width, int height, std::string imageName, std::string soundName, std::function<void()> onClick, UiController& uiController);
        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
};