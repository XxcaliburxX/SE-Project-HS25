#pragma once
#include "client/uiController.h"
#include <client/panels/guiElement.h>
#include <SFML/System/Vector2.hpp>

class Switch: public GuiElement{
    private:
        int x, y, width, height;
        int onSoundId, offSoundId;
        int circleImageId, onImageId, offImageId;

        float turned_on_progress = 0;

        UiController& uiController;
        std::function<void()> onTurnOn;
        std::function<void()> onTurnOff;
    public:
        bool turned_on = false;
        Switch(int x, int y, int width, int height, std::string circleImageName, std::string onImageName, std::string offImageName, std::string onSoundName, std::string offSoundName, std::function<void()> onTurnOn, std::function<void()> onTurnOff, UiController& uiController, bool initialState = false);
        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
};