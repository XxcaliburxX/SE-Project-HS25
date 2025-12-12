#include <filesystem>
#include <algorithm>
#include <iostream>
#include "client/panels/videoPanel.h"

// for meme testing purposes, this file was partially ai generated XD

/**
* @file videoPanel.cpp
* @brief Implementation of the VideoPanel class
*/


namespace fs = std::filesystem;

/**
* @class VideoPanel
* @brief Represents the video playback panel in the UI
*/

/**
* @brief Constructs a VideoPanel object
* @param ui Reference to the UI controller
* @param framesFolder Path to the folder containing video frames
* @param audioPath Path to the audio file to play alongside the video
* @param fps Frames per second for video playback
* @param preloadFrames Boolean indicating whether to preload all frames into memory
*/
VideoPanel::VideoPanel(UiController& ui, const std::string& framesFolder, const std::string& audioPath,
                        float fps, bool preloadFrames)
                        : Panel(ui), ui(ui), framesFolder(framesFolder), audioPath(audioPath),
                        fps(fps), preloadFrames(preloadFrames) {
    frameDuration = (fps > 0.f) ? (1.f / fps) : (1.f / 30.f);
}

/// @brief Destructs the VideoPanel object
VideoPanel::~VideoPanel() = default;

/// @brief Called when entering the video panel
void VideoPanel::on_enter() {
    std::cout << "Entering VideoPanel." << std::endl;

    if (frameFiles.empty()) {
        if (!loadFrameList()) {
            std::cerr << "VideoPanel: failed to load frame list from " << framesFolder << std::endl;
            ui.switchToPanel("title");
            return;
        }
    }

    if (preloadFrames && textures.empty()) {
        if (!preloadTextures()) {
            std::cerr << "VideoPanel: preload failed" << std::endl;
            ui.switchToPanel("title");
            return;
        }
    }

    if (preloadFrames) {
        if (!textures.empty()) {
            sprite = std::make_unique<sf::Sprite>(*textures[0]);
        }
    } else {
        if (!loadFrameIntoTexture(0)) {
            ui.switchToPanel("title");
            return;
        }
        sprite = std::make_unique<sf::Sprite>(streamTexture);
    }

    // adjust frame to window
    if (sprite) {
        auto texSize = sprite->getTexture().getSize();
        sf::Vector2f targetSize(1920.f, 1080.f);
        sf::Vector2f scale(
            targetSize.x / static_cast<float>(texSize.x),
            targetSize.y / static_cast<float>(texSize.y)
        );
        sprite->setScale(scale);
        sprite->setPosition({0.f, 0.f});
    }

    if (!audioPath.empty()) {
        if (!music.openFromFile(audioPath)) {
            std::cerr << "VideoPanel: failed to open audio " << audioPath << std::endl;
        } else {
            music.play();
        }
    }

    currFrameIdx = 0;
    reachedEnd = false;
    clock.restart();
    playing = true;
}

/// @brief Called when exiting the video panel
void VideoPanel::on_exit() {
    std::cout << "Exiting VideoPanel." << std::endl;
    music.stop();
}

/// @brief Updates the video panel state
void VideoPanel::tick() {
    if (!playing || !sprite) return;
    if (frameFiles.empty()) return;

    float time = clock.getElapsedTime().asSeconds();

    std::size_t targetIndex = time / frameDuration;

    if (targetIndex >= frameFiles.size()) {
        targetIndex = frameFiles.size() - 1;
        reachedEnd = true;
    }

    if (targetIndex != currFrameIdx) {
        currFrameIdx = targetIndex;

        if (preloadFrames) {
            if (currFrameIdx < textures.size()) {
                sprite->setTexture(*textures[currFrameIdx], true);
            }
        } else {
            if (loadFrameIntoTexture(currFrameIdx)) {
                sprite->setTexture(streamTexture, true);
            }
        }
    }

    if (reachedEnd && ui.areAssetsLoaded()) {
        playing = false;
        ui.switchToPanel("title");
    }
}

/**
* @brief Draws the video panel on the given render window
* @param window The SFML render window
*/
void VideoPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    if (sprite) {
        window.draw(*sprite);
    }
}

/**
* @brief Handles input events for the video panel
* @param event The SFML event to handle
* @param window The SFML render window
*/
void VideoPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (event.is<sf::Event::KeyPressed>() || event.is<sf::Event::MouseButtonPressed>()) {
        if (ui.areAssetsLoaded()) {
            playing = false;
            ui.switchToPanel("title");
        }
    }
}

/**
* @brief Loads the list of frame files from the frames folder
* @return True if the frame list was loaded successfully, false otherwise
*/
bool VideoPanel::loadFrameList() {
    frameFiles.clear();

    if (!fs::exists(framesFolder) || !fs::is_directory(framesFolder)) {
        std::cerr << "VideoPanel: frames folder does not exist: " << framesFolder << std::endl;
        return false;
    }

    for (auto &p : fs::directory_iterator(framesFolder)) {
        if (!p.is_regular_file()) continue;

        auto path = p.path();

        std::string ext = path.extension().string();

        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c){return std::tolower(c);});
        if (ext == ".png" || ext == ".jpg" || ext == ".jpeg") {
            frameFiles.push_back(path.string());
        }
    }

    if (frameFiles.empty()) {
        std::cerr << "VideoPanel: no frames found in " << framesFolder << std::endl;
        return false;
    }

    std::sort(frameFiles.begin(), frameFiles.end());

    return true;
}

/**
* @brief Preloads all frame textures into memory
* @return True if all textures were preloaded successfully, false otherwise
*/
bool VideoPanel::preloadTextures() {
    textures.clear();
    textures.reserve(frameFiles.size());

    try {
        for (const std::string &f : frameFiles) {
            auto t = std::make_unique<sf::Texture>();

            if (!t->loadFromFile(f)) {
                std::cerr << "VideoPanel: preload failed for " << f << std::endl;
                return false;
            }
            t->setSmooth(true);
            textures.emplace_back(std::move(t));
        }
    } catch (const std::bad_alloc&) {
        std::cerr << "VideoPanel: preload failed (out of memory)" << std::endl;
        textures.clear();
        return false;
    }
    return true;
}

/**
* @brief Loads a single frame into the streaming texture
* @param idx The index of the frame to load
* @return True if the frame was loaded successfully, false otherwise
*/
bool VideoPanel::loadFrameIntoTexture(std::size_t idx) {
    if (idx >= frameFiles.size()) return false;

    if (!streamTexture.loadFromFile(frameFiles[idx])) {
        std::cerr << "VideoPanel: failed to load frame " << frameFiles[idx] << std::endl;
        return false;
    }

    streamTexture.setSmooth(true);
    return true;
}