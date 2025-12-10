#pragma once
#include "client/panels/panel.h"
#include "client/panels/button.h"
#include "client/panels/switch.h"

/* Defines the main title screen of the game. Contains options to host or join a lobby
 * as well as adjusting in-game settings. It is the first panel to be displayed on startup.
 */

class TitlePanel : public Panel {
private:
    std::unique_ptr<Button> hostButton;
    std::unique_ptr<Button> joinButton;
    std::unique_ptr<Button> settingsButton;
    std::unique_ptr<Button> creditsButton;
    std::unique_ptr<Button> gameButton;
    std::unique_ptr<Button> reconnectButton;

    sf::Clock logoClock;
    float logoBaseScale = 0.9f;     // scale
    float logoScaleAmp = 0.03f;     // scale oscillation
    float logoScaleFreq = 0.4f;     // scale Hz

    float logoRotAmp = 4.0f;        // rotation
    float logoRotFreq = 0.4f;       // rotation Hz

    long filipTime;
    bool laughed = true;

    bool showReconnectPrompt = false;
    sf::Clock reconnectClock;
    float reconnectDuration = 30.f;

public:
    TitlePanel(UiController& uiController);
    
    void tick() override;
    void draw(sf::RenderWindow& window) override;
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    void on_enter() override;
    void on_exit() override;
};