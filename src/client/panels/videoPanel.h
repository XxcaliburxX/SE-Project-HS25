#pragma once

#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "client/panels/panel.h"
#include "client/uiController.h"

class VideoPanel : public Panel {
    public:
        VideoPanel(UiController& ui, const std::string& framesFolder, const std::string& audioPath,
                  float fps = 30.f, bool preloadFrames = false);

        ~VideoPanel() override;

        void on_enter() override;
        void on_exit() override;
        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    private:
        bool loadFrameList();
        bool preloadTextures();
        bool loadFrameIntoTexture(std::size_t idx);

        UiController& ui;
        std::string framesFolder;
        std::string audioPath;
        float fps;
        bool preloadFrames;

        std::vector<std::string> frameFiles;
        std::vector<std::unique_ptr<sf::Texture>> textures;

        sf::Texture streamTexture;
        std::unique_ptr<sf::Sprite> sprite;

        std::size_t currFrameIdx = 0;
        float frameDuration = 1.f / 30.f;
        sf::Clock clock;
        bool playing = false;
        bool reachedEnd = false;

        sf::Music music;
};
