#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <filesystem>
#include <optional>
#include "uiController.h"
#include "client/soundmanager.h"
#include "client/imagemanager.h"
#include "client/panels/titlePanel.h"
#include "client/panels/panel2.h"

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

UiController::UiController(const std::filesystem::path& assetPath){
    std::cout << "Starting uiController..." << std::endl;
    
    std::cout << "Initializing SoundManager..." << std::endl;
    soundManager.init(assetPath);

    std::cout << "Initializing ImageManager..." << std::endl;
    imageManager.init(assetPath);

    std::cout << "Creating window..." << std::endl;
    window.create(sf::VideoMode(sf::Vector2u{800u, 600u}), "Rummikub Extreme!");

    // Add panels
    panels["title"] = new TitlePanel(*this);
    panels["panel2"] = new Panel2(*this);
    currentPanel = panels["title"];
    currentPanel->on_enter();
}

/* window creation and event handling should occur in the main thread */
void UiController::loop(){
    //soundManager.play(soundManager.getIdFromFilename("lobby-classic-game-halloween.mp3"));
    std::cout << "Starting UiController loop..." << std::endl;
    window.setFramerateLimit(60);
    while(window.isOpen()){
        if (nextPanel != nullptr){
            soundManager.play(soundManager.getIdFromFilename("woosh.mp3"));

            currentPanel->on_exit();
            currentPanel = nextPanel;
            nextPanel->on_enter();
            nextPanel = nullptr;
        }
        while (auto maybeEvent = window.pollEvent()) {
            const auto& event = *maybeEvent;

            if (event.is<sf::Event::Closed>())
                window.close();
            
            // Forward the event to the panel
            currentPanel->handle_event(event);
        }
        currentPanel->draw(window);

        window.display();
    }
}

void UiController::switchToPanel(const std::string& panelName){
    auto it = panels.find(panelName);
    if(it != panels.end()){
        nextPanel = it->second;
        std::cout << "Switched to panel: " << panelName << std::endl;
    } else {
        std::cerr << "Panel not found: " << panelName << std::endl;
    }
}