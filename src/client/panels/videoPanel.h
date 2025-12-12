#pragma once

#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "client/panels/panel.h"
#include "client/uiController.h"

/**
* @file videoPanel.h
* @brief Header file for the VideoPanel class
*/

/**
* @class VideoPanel
* @brief Represents the video playback panel in the UI
*/
class VideoPanel : public Panel {
    public:
        /**
        * @brief Constructs a VideoPanel object
        * @param ui Reference to the UI controller
        * @param framesFolder Path to the folder containing video frames
        * @param audioPath Path to the audio file to play alongside the video
        * @param fps Frames per second for video playback
        * @param preloadFrames Boolean indicating whether to preload all frames into memory
        */
        VideoPanel(UiController& ui, const std::string& framesFolder, const std::string& audioPath,
                  float fps = 30.f, bool preloadFrames = false);

        /// @brief Destructs the VideoPanel object
        ~VideoPanel() override;

        /// @brief Called when entering the video panel
        void on_enter() override;

        /// @brief Called when exiting the video panel
        void on_exit() override;

        /// @brief Updates the video panel state
        void tick() override;

        /**
        * @brief Draws the video panel on the given render window
        * @param window The SFML render window
        */
        void draw(sf::RenderWindow& window) override;

        /**
        * @brief Handles input events for the video panel
        * @param event The SFML event to handle
        * @param window The SFML render window
        */
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    private:
        /// @brief Loads the list of frame files from the frames folder
        /// @return True if the frame list was loaded successfully, false otherwise
        bool loadFrameList();

        /// @brief Preloads all frame textures into memory
        /// @return True if all textures were preloaded successfully, false otherwise
        bool preloadTextures();

        /**
        * @brief Loads a single frame into the streaming texture
        * @param idx The index of the frame to load
        * @return True if the frame was loaded successfully, false otherwise
        */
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
