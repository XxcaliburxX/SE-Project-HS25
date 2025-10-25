#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <filesystem>
#include "client/soundmanager.h"
#include "client/imagemanager.h"


class Gui{
    sf::RenderWindow window;
    SoundManager soundManager;
    ImageManager imageManager;
    public:
        Gui(const std::filesystem::path& assetPath);
        void loop();
};