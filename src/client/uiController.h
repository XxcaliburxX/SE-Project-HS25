#pragma once

class UiController;

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <filesystem>
#include "client/soundmanager.h"
#include "client/imagemanager.h"
#include "client/fontmanager.h"
#include "client/panels/panel.h"
#include <map>

class UiController{
    private:
        sf::RenderWindow window;
        std::map<std::string, Panel*> panels;
        Panel* currentPanel = nullptr;
        Panel* nextPanel = nullptr;

    public:
        SoundManager soundManager;
        ImageManager imageManager;
        FontManager fontManager;

        void loop();
        UiController(const std::filesystem::path& assetPath);
        void switchToPanel(const std::string& panelName);
};