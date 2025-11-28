#pragma once
#include "client/panels/button.h"

#include "client/panels/panel.h"
class CreditsPanel : public Panel {
private:
    std::unique_ptr<Button> returnButton;
    std::unique_ptr<Button> testButton;
    int intro_text = 0;
    std::string text;
    int animation = 0;
    float animation_timer = 0;
    unsigned long start_time_animation = 0;
    int animation_duration = 4000;//ms

    bool showingImage = false;
    std::string currImage;
    size_t imageAnimation = 0;

public:
    CreditsPanel(UiController& uiController);
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
    void on_enter() override;
    void on_exit() override;
};