#pragma once

#include <client/panels/guiElement.h>
#include <functional>

class UiController;

class Slider : public GuiElement {
public:
    Slider(int x, int y, int width, int height, UiController& uiController, float initialValue = 0.5f,
        std::function<void(float)> onChange = {}, const std::string& knobTexture = "");

    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    float getValue() const;
    void setValue(float v);

private:
    int x, y, width, height;
    float value; // 0.0 .. 1.0
    bool dragging = false;
    UiController& uiController;
    std::function<void(float)> onChange;

    std::string knobTexture;
};
