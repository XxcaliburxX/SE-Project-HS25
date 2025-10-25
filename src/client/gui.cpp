#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <filesystem>
#include <optional>
#include <algorithm>

void createWindow(const std::filesystem::path& assetDir) {
    // SFML 3: VideoMode now takes a Vector2u for size
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u{800u, 600u}), "SFML Test Window");

    // Image path (inside asset dir)
    auto imagePath = assetDir / "images" / "meme.jpg";
    // Audio path (inside asset dir)
    auto musicPath = assetDir / "sounds" / "lobby-classic-game-halloween.mp3";

    // Load image asset
    sf::Texture texture;
    namespace fs = std::filesystem;
    if (!imagePath.empty() && fs::exists(imagePath)) {
        if (!texture.loadFromFile(imagePath.string())) {
            std::cerr << "Warning: failed to load " << imagePath << std::endl;
        }
    } else {
        std::cerr << "Warning: image not found at " << imagePath << std::endl;
    }

    // Load music (streaming)
    sf::Music music;
    if (!musicPath.empty() && fs::exists(musicPath)) {
        if (!music.openFromFile(musicPath.string())) {
            std::cerr << "Warning: failed to open music " << musicPath << std::endl;
        } else {
            music.setLooping(true);
            music.play();
        }
    } else {
        std::cerr << "Warning: music not found at " << musicPath << std::endl;
    }

    bool haveTexture = (texture.getSize().x > 0 && texture.getSize().y > 0);
    // Create sprite only if texture loaded
    std::optional<sf::Sprite> spriteOpt;
    if (haveTexture) {
        sf::Vector2u texSize = texture.getSize();
        sf::Vector2u winSize = window.getSize();
        float scaleX = static_cast<float>(winSize.x) / static_cast<float>(texSize.x);
        float scaleY = static_cast<float>(winSize.y) / static_cast<float>(texSize.y);
        float scale = std::min(scaleX, scaleY);

        spriteOpt.emplace(texture);
        sf::Sprite& sprite = *spriteOpt;
        // SFML 3: setScale takes a Vector2f
        sprite.setScale(sf::Vector2f{scale, scale});

        // Center the sprite in the window (setPosition takes a Vector2f)
        sf::Vector2f spriteSize(static_cast<float>(texSize.x) * scale,
                                static_cast<float>(texSize.y) * scale);
        sprite.setPosition(sf::Vector2f{(static_cast<float>(winSize.x) - spriteSize.x) / 2.f,
                                        (static_cast<float>(winSize.y) - spriteSize.y) / 2.f});
    }

    while (window.isOpen()) {
        // SFML 3: pollEvent() returns std::optional<Event>
        while (auto maybeEvent = window.pollEvent()) {
            const auto& event = *maybeEvent;
            // Check the event subtype using the new type-safe helpers
            if (event.is<sf::Event::Closed>())
                window.close();
        }

        window.clear(sf::Color::Black);
        // Draw the sprite if texture loaded
        if (spriteOpt) {
            window.draw(*spriteOpt);
        }
        window.display();
    }
}