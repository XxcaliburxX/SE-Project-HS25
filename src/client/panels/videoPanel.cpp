#include <filesystem>
#include <algorithm>
#include <iostream>
#include "client/panels/videoPanel.h"

// for meme testing purposes, this file was partially ai generated XD

namespace fs = std::filesystem;

VideoPanel::VideoPanel(UiController& ui, const std::string& framesFolder, const std::string& audioPath,
                        float fps, bool preloadFrames)
                        : Panel(ui), ui(ui), framesFolder(framesFolder), audioPath(audioPath),
                        fps(fps), preloadFrames(preloadFrames) {
    frameDuration = (fps > 0.f) ? (1.f / fps) : (1.f / 30.f);
}

VideoPanel::~VideoPanel() = default;

void VideoPanel::on_enter() {
    std::cout << "Entering VideoPanel." << std::endl;

    currFrameIdx = 0;
    clock.restart();
    playing = false;

    if (!loadFrameList()) {
        std::cerr << "VideoPanel: failed to load frame list from " << framesFolder << std::endl;
        ui.switchToPanel("title");
        return;
    }

    if (preloadFrames) {
        if (!preloadTextures()) {
            std::cerr << "VideoPanel: preload failed, proceeding in streaming mode" << std::endl;
        }
    }

    if (!audioPath.empty()) {
        if (!music.openFromFile(audioPath)) {
            std::cerr << "VideoPanel: failed to open audio " << audioPath << std::endl;
        } else {
            music.play();
        }
    }

    sprite.reset();

    if (preloadFrames && !textures.empty()) {
        sprite = std::make_unique<sf::Sprite>(*textures[0]);
    } else if (!frameFiles.empty()) {
        if (!streamTexture.loadFromFile(frameFiles[0])) {
            std::cerr << "VideoPanel: failed to load frame " << frameFiles[0] << std::endl;
            ui.switchToPanel("title");
            return;
        }
        sprite = std::make_unique<sf::Sprite>(streamTexture);

    } else {
        std::cerr << "VideoPanel: no frames available to play" << std::endl;
        ui.switchToPanel("title");
        return;
    }

    // adjust frame to window
    if (sprite) {
        sf::Vector2u winSize(1920, 1080);
        if (winSize.x > 0 && winSize.y > 0) {
            sf::FloatRect sb = sprite->getLocalBounds();
            if (sb.size.x > 0 && sb.size.y > 0) {
                float sx = static_cast<float>(winSize.x) / sb.size.x;
                float sy = static_cast<float>(winSize.y) / sb.size.y;
                float s = std::min(sx, sy);
                sprite->setScale({s, s});

                sf::FloatRect gb = sprite->getGlobalBounds();
                sprite->setPosition({(winSize.x - gb.size.x) * 0.5f, (winSize.y - gb.size.y) * 0.5f});
            }
        }
    }

    clock.restart();
    playing = true;
}

void VideoPanel::on_exit() {
    std::cout << "Exiting VideoPanel." << std::endl;
    music.stop();
}

void VideoPanel::tick() {
    if (!playing) return;

    float time = clock.getElapsedTime().asSeconds();

    std::size_t currFrame = time / frameDuration;

    // reached end
    if (currFrame >= frameFiles.size()) {
        playing = false;
        music.stop();
        ui.switchToPanel("title");
        return;
    }

    if (currFrame != currFrameIdx) {
        currFrameIdx = currFrame;

        // update texture
        if (preloadFrames) {
            // load texture
            if (currFrameIdx < textures.size() && textures[currFrameIdx]) {
                if (!sprite) {
                    sprite = std::make_unique<sf::Sprite>(*textures[currFrameIdx]);
                } else {
                    sprite->setTexture(*textures[currFrameIdx], true);
                }
            } else {
                std::cerr << "VideoPanel: missing preloaded texture for frame " << currFrameIdx << std::endl;
            }
        } else {
            // streaming instead
            if (!streamTexture.loadFromFile(frameFiles[currFrameIdx])) {
                std::cerr << "VideoPanel: failed to load frame " << frameFiles[currFrameIdx] << std::endl;
            } else {
                if (!sprite) {
                    sprite = std::make_unique<sf::Sprite>(streamTexture);
                } else {
                    sprite->setTexture(streamTexture, true);
                }
            }
        }

        // re-adjust
        if (sprite) {
            sf::Vector2u winSize(1920, 1080);
            if (winSize.x > 0 && winSize.y > 0) {
                sf::FloatRect sb = sprite->getLocalBounds();
                if (sb.size.x > 0 && sb.size.y > 0) {
                    float sx = static_cast<float>(winSize.x) / sb.size.x;
                    float sy = static_cast<float>(winSize.y) / sb.size.y;
                    float s = std::min(sx, sy);
                    sprite->setScale({s, s});

                    sf::FloatRect gb = sprite->getGlobalBounds();
                    sprite->setPosition({(winSize.x - gb.size.x) * 0.5f, (winSize.y - gb.size.y) * 0.5f});
                }
            }
        }
    }
}

void VideoPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    if (sprite) {
        window.draw(*sprite);
    }
}

void VideoPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (event.is<sf::Event::KeyPressed>() || event.is<sf::Event::MouseButtonPressed>()) {
        music.stop();
        playing = false;
        ui.switchToPanel("title");
    }
}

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
            textures.emplace_back(std::move(t));
        }
    } catch (const std::bad_alloc&) {
        std::cerr << "VideoPanel: preload failed (out of memory)" << std::endl;
        textures.clear();
        return false;
    }
    return true;
}