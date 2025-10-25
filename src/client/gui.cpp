#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <filesystem>
#include <optional>
#include "gui.h"
#include "client/soundmanager.h"
#include "client/imagemanager.h"

std::filesystem::path get_asset_path(int argc, char** argv){
    std::filesystem::path exePath;
    exePath = std::filesystem::absolute(argv[0]);
    std::filesystem::path exeDir = exePath.parent_path();

    // Try several likely locations relative to the executable
    std::vector<std::filesystem::path> candidates = {
        exeDir / "assets",
        exeDir.parent_path() / "assets",
        exeDir / "../assets",
        exeDir.parent_path().parent_path() / "assets",
    };

    std::filesystem::path assetPath;
    for (int i=0;i<candidates.size();i++) {
        if (std::filesystem::exists(candidates[i])) {
            assetPath = std::filesystem::canonical(candidates[i]);
            printf("Found asset at index %d: %s\n", i, assetPath.c_str());
            break;
        }
    }
    return assetPath;
}

Gui::Gui(const std::filesystem::path& assetPath){
    std::cout << "Starting GUI..." << std::endl;
    
    std::cout << "Initializing SoundManager..." << std::endl;
    soundManager.init(assetPath);

    std::cout << "Initializing ImageManager..." << std::endl;
    imageManager.init(assetPath);

    std::cout << "Creating window..." << std::endl;
    window.create(sf::VideoMode(sf::Vector2u{800u, 600u}), "Rummikub Extreme!");

    

}

/* window creation and event handling should occur in the main thread */
void Gui::loop(){
    soundManager.play(soundManager.getIdFromFilename("lobby-classic-game-halloween.mp3"));
    std::cout << "Starting GUI loop..." << std::endl;
    while(window.isOpen()){
        while (auto maybeEvent = window.pollEvent()) {
            const auto& event = *maybeEvent;
            // Check the event subtype using the new type-safe helpers
            if (event.is<sf::Event::Closed>())
                window.close();
            
            if(event.is<sf::Event::KeyPressed>())
                soundManager.play(soundManager.getIdFromFilename("pen-click.mp3"));
        }

        window.clear(sf::Color::Black);

        //draw image
        if (const sf::Texture* texture = imageManager.getTexture(imageManager.getIdFromFilename("meme.jpg"))) {
            sf::Sprite sprite(*texture);

            sf::Vector2f targetSize(500, 500);
            sf::FloatRect bounds = sprite.getLocalBounds();
            sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

            window.draw(sprite);
        }

        window.display();
    }
}