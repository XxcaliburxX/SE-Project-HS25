#include "client/panels/titlePanel.h"
#include "client/panels/button.h"
#include "client/panels/panel.h"
#include <iostream>
#include "client/panels/switch.h"
#include "client/uiController.h"
#include "client/soundmanager.h"
#include <cmath>

#include "connectionPanel.h"
#include "client/clientApp.h"
#include "client/networkClient.h"

float twoPie = 6.28318530717958647692f;


TitlePanel::TitlePanel(UiController& uiController) : Panel(uiController) {
    hostButton = std::make_unique<Button>(960, 550, 0, 0, sf::Vector2f(0.4, 0.4), "title_button.png",
        "ui-click.mp3", "Host", [&]() {
        auto cp = dynamic_cast<ConnectionPanel*>(uiController.getPanel("connection"));
            if (cp) cp->toggleHost();

        uiController.switchToPanel("connection");
    }, uiController, 90);

    joinButton = std::make_unique<Button>(960, 750, 0, 0, sf::Vector2f(0.4, 0.4), "title_button.png",
        "ui-click.mp3", "Join", [&]() {
            auto cp = dynamic_cast<ConnectionPanel*>(uiController.getPanel("connection"));
                if (cp) cp->toggleJoin();

            uiController.switchToPanel("connection");
    }, uiController, 90);

    settingsButton = std::make_unique<Button>(960, 950, 0, 0, sf::Vector2f(0.4, 0.4), "title_button.png",
        "ui-click.mp3", "Settings", [&]() {
        uiController.switchToPanel("settings");
    }, uiController, 90);

    creditsButton = std::make_unique<Button>(1770, 1000, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "ui-click.mp3", "Credits", [&]() {
        uiController.switchToPanel("credits");
    }, uiController);

    gameButton = std::make_unique<Button>(150, 1000, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "ui-click.mp3", "Debug", [&]() {
        uiController.switchToPanel("debuggame");
    }, uiController);

    reconnectButton = std::make_unique<Button>(300, 700, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "ui-click.mp3", "Reconnect", [&]() {
            auto* app = uiController.getClientApp();

            auto* nc = uiController.getNetworkClient();

            if (!app || !nc) return;

            const auto& info = app->getReconnectInfo();
            if (!info.disconnected) return;


            if (!nc->isConnected()) {
                std::string lastAddress = uiController.getClientApp()->getUsedServerAddress();
                int port = uiController.getClientApp()->getUsedServerPort();

                bool successful = false;

                try {
                    successful = nc->connectServer(lastAddress, static_cast<uint16_t>(port));
                } catch (const std::exception& e) {
                    uiController.setNotificationColor(sf::Color::Red);
                    uiController.displayNotification(std::string("Could not connect to server: ") + e.what());
                    return;
                } catch (...) {
                    uiController.setNotificationColor(sf::Color::Red);
                    uiController.displayNotification("Could not connect to server (unkown error)");
                    return;
                }

                if (!successful) {
                    uiController.setNotificationColor(sf::Color::Red);
                    uiController.displayNotification("Server does not exist!");
                    return;
                }
            }

            if (nc->isConnected()) {
                Message m;
                m.type = rummikub::common::MessageType::REJOINLOBBYREQUEST;
                m.payload = nlohmann::json::object();
                m.payload["lobbyId"] = info.lobbyId;
                m.payload["playerId"] = info.playerId;

                nc->sendMessage(m);

                uiController.switchToPanel(info.wasInGame ? "game" : "lobby");
            }
    }, uiController);

    logoClock.restart();
    //uiController.soundManager.play(uiController.soundManager.getIdFromFilename("titlescreen_groove.mp3"));
}

void TitlePanel::tick(){
    hostButton->tick();
    joinButton->tick();
    settingsButton->tick();
    creditsButton->tick();
    gameButton->tick();
    //std::cout << "Ticking TitlePanel." << std::endl;

    if (showReconnectPrompt) {
        reconnectButton->tick();

        float timeElapsed = reconnectClock.getElapsedTime().asSeconds();

        if (timeElapsed >= reconnectDuration) {
            showReconnectPrompt = false;

            if (auto* app = uiController.getClientApp()) {
                app->clearReconnectInfo();
            }
        }
    }

    //filip
    unsigned long current_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();

    if(current_time > filipTime + 10000){
        filipTime = current_time + random() % 100000;
        laughed = false;
    }

    if(current_time > filipTime && !laughed){
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("man-scream.mp3"));
        laughed = true;
    }
}
void TitlePanel::on_enter() {
    std::cout << "Entering TitlePanel." << std::endl;

    if (!uiController.inSettings) {
        uiController.soundManager.stopAllMusic();
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
        uiController.soundManager.play(uiController.soundManager.getIdFromFilename("titlescreen_groove.mp3"));
    } else {
        uiController.inSettings = false;
    }

    logoClock.restart();

    auto* app = uiController.getClientApp();
    showReconnectPrompt = app && app->hasReconnectInfo();

    if (showReconnectPrompt) {
        reconnectClock.restart();
    }
}

void TitlePanel::on_exit() {
    std::cout << "Exiting TitlePanel." << std::endl;
    //uiController.soundManager.stopAllMusic();
}

void TitlePanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("newTitleBG.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    // draw logo image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("title_logo.png"))) {
        sf::Sprite sprite(*texture);
        sprite.setOrigin({static_cast<float>(texture->getSize().x) / 2, static_cast<float>(texture->getSize().y) / 2});
        sprite.setPosition({960, 230});

        float t = logoClock.getElapsedTime().asSeconds();

        float rot = logoRotAmp * std::sin(twoPie * logoRotFreq * t);

        float scale = logoBaseScale + logoScaleAmp * std::sin(twoPie * logoScaleFreq * t);

        sprite.setRotation(sf::degrees(rot));
        sprite.setScale({scale, scale});

        window.draw(sprite);
    }

    // draw buttons
    hostButton->draw(window);
    joinButton->draw(window);
    settingsButton->draw(window);
    creditsButton->draw(window);
    gameButton->draw(window);

    if (showReconnectPrompt) {
        reconnectButton->draw(window);

        float remaining = std::max(0.f, reconnectDuration - reconnectClock.getElapsedTime().asSeconds());

        sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));

        if (font) {
            sf::Text txt(*font);
            txt.setCharacterSize(40);
            txt.setFillColor(sf::Color::White);
            txt.setOutlineColor(sf::Color::Black);
            txt.setOutlineThickness(3.f);

            txt.setString("Reconnect to previous game? (" + std::to_string(static_cast<int>(std::ceil(remaining))) + "s)");
            sf::FloatRect bounds = txt.getLocalBounds();
            txt.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f});
            txt.setPosition({300.f, 650.f});

            window.draw(txt);
        }
    }

    //draw filip
    long current_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();

    if(current_time > filipTime && current_time < filipTime + 4000){
        float progress = (current_time - filipTime) / 4000.f;
        //draw Filip
        if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("Filip.png"))) {
            sf::Sprite sprite(*texture);
            sprite.setOrigin({static_cast<float>(texture->getSize().x) / 2, static_cast<float>(texture->getSize().y) / 2});
            sprite.setPosition({1700.f, 1400.f - static_cast<float>(sin(progress * 3.14159f)) * 500.f});
            float scale = 0.3f;
            sprite.setScale({scale, scale});
            window.draw(sprite);
        }
    }
}

void TitlePanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    hostButton->handle_event(event, window);
    joinButton->handle_event(event, window);
    settingsButton->handle_event(event, window);
    creditsButton->handle_event(event, window);
    gameButton->handle_event(event, window);

    if (showReconnectPrompt) {
        reconnectButton->handle_event(event, window);
    }
}