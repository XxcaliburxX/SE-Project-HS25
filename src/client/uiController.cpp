#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <filesystem>
#include <optional>
#include <chrono>
#include <thread>
#include "uiController.h"
#include "networkClient.h"
#include "clientApp.h"
#include "client/soundmanager.h"
#include "client/imagemanager.h"
#include "client/panels/titlePanel.h"
#include "client/panels/lobbylistPanel.h"
#include "client/panels/panel2.h"
#include "client/panels/settingsPanel.h"
#include "client/panels/creditsPanel.h"
#include "panels/connectionPanel.h"
#include "panels/gamePanel.h"
#include "panels/videoPanel.h"
#include "client/panels/lobbyPanel.h"
#include "client/panels/debugGamePanel.h"

/**
* @file uiController.cpp
* @brief Implementation of the UiController class responsible for managing the user interface.
*/

/**
* @brief Constructor for UiController.
* @param assetPath The path to the assets directory.
* @param app Pointer to the ClientApp instance.
*/
UiController::UiController(const std::filesystem::path& assetPath, ClientApp* app)
    : clientApp(app), assetsPath(assetPath), chatOverlay(*this) {
    std::cout << "Starting uiController..." << std::endl;

    std::cout << "Creating window..." << std::endl;
    window.create(sf::VideoMode(sf::Vector2u{1920u, 1080u}), "Rummikub Extreme!");

    sf::View view;
    view.setSize(sf::Vector2f(1920.f, 1080.f));
    view.setCenter(sf::Vector2f(1920.f / 2.f, 1080.f / 2.f));
    window.setView(view);

    window.setVerticalSyncEnabled(true);
    
    /*{//starting image
        
        sf::Texture texture;
        if (texture.loadFromFile((assetPath / ((std::chrono::system_clock::now().time_since_epoch().count() % 2) ? "images/startup_image1.jpg" : "images/startup_image2.jpeg")).string())) {
            sf::Sprite sprite(texture);

            sf::Vector2f targetSize(1920.f, 1080.f);
            sf::FloatRect bounds = sprite.getLocalBounds();
            sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

            window.draw(sprite);
        }
        window.display();

        while (auto maybeEvent = window.pollEvent()) {
            const auto& event = *maybeEvent;

            if (event.is<sf::Event::Closed>())window.close();

            std::cout << "Event while starting." << std::endl;

        }
    }*/

    panels["video"] = new VideoPanel(*this, "../assets/video/demo/frames", "../assets/video/demo/audio/demo.ogg", 30.f, false);
    panels["intro"] = new VideoPanel(*this, "../assets/video/intro/frames", "", 30.f, false);

    currentPanel = panels["intro"];
    currentPanel->on_enter();

    std::filesystem::path assetsPathCopy = assetsPath;

    std::thread loader([this, assetsPathCopy]() {
        std::cout << "Asset loading started..." << std::endl;

        std::cout << "Initializing SoundManager..." << std::endl;
        soundManager.init(assetsPathCopy);

        std::cout << "Initializing ImageManager..." << std::endl;
        imageManager.init(assetsPathCopy);

        std::cout << "Initializing FontManager..." << std::endl;
        fontManager.init(assetsPathCopy);

        managersLoaded.store(true);
        std::cout << "Asset loading finished." << std::endl;
    });

    loader.detach();
}

/// @brief Destructor for UiController.
UiController::~UiController() {
    for (auto& panel : panels) {
        if (panel.second) {
            panel.second->on_exit();
            delete panel.second;
        }
    }
}

/// @brief Requests the UI controller to quit.
void UiController::requestQuit() {
    shouldQuit = true;
}

/// @brief Sets the network client for the UI controller.
/// @param client Pointer to the NetworkClient instance.
void UiController::setNetworkClient(NetworkClient* client) {
    networkClient = client;
}

/**
* @brief Resizes the view to maintain a fixed aspect ratio.
* @param window The SFML render window.
* @param view The SFML view to resize.
*/
void resizeView_fixed_ratio(sf::RenderWindow& window, sf::View& view) {
    float windowRatio = float(window.getSize().x) / window.getSize().y;
    float viewRatio = view.getSize().x / view.getSize().y;
    float sizeX = 1.0f;
    float sizeY = 1.0f;
    float posX = 0.0f;
    float posY = 0.0f;

    if (windowRatio > viewRatio) {
        // Window is wider: add black bars on sides
        sizeX = viewRatio / windowRatio;
        posX = (1.0f - sizeX) / 2.0f;
    } else {
        // Window is taller: add black bars on top/bottom
        sizeY = windowRatio / viewRatio;
        posY = (1.0f - sizeY) / 2.0f;
    }

    view.setViewport(sf::FloatRect(sf::Vector2f(posX, posY), sf::Vector2f(sizeX, sizeY)));
}

/**
* @brief Resizes the view to fixed dimensions.
* @param window The SFML render window.
* @param view The SFML view to resize.
* @param targetWidth The target width.
* @param targetHeight The target height.
*/
void resize_fixed(sf::RenderWindow& window, sf::View& view, unsigned int targetWidth, unsigned int targetHeight) {
    view.setSize(sf::Vector2f(static_cast<float>(targetWidth), static_cast<float>(targetHeight)));
}

/// @brief Initializes the custom mouse cursor.
void UiController::initCustomCursor() {
    if (customCursorInitialized) return;

    int texId = imageManager.getIdFromFilename("mouseCursor.png");
    const sf::Texture* texture = imageManager.getTexture(texId);

    if (!texture) {
        std::cerr << "Custom cursor: texture not found" << std::endl;
        return;
    }

    sf::Image srcImage = texture->copyToImage();
    sf::Vector2u srcSize = srcImage.getSize();

    if (srcSize.x == 0 || srcSize.y == 0) {
        std::cerr << "Custom cursor: texture has invalid size" << std::endl;
        return;
    }

    sf::Vector2u size = srcImage.getSize();
    const std::uint8_t* pixels = srcImage.getPixelsPtr();

    sf::Vector2u clickPoint(0, 0);

    auto cursorOpt = sf::Cursor::createFromPixels(pixels, srcSize, clickPoint);

    if (!cursorOpt) {
        std::cerr << "Custom cursor: load from pixels failed" << std::endl;
        return;
    }

    customCursor = std::move(*cursorOpt);
    window.setMouseCursor(*customCursor);
    customCursorInitialized = true;

    std::cout << "Custom cursor initialized" << std::endl;
}



/// @brief Main loop of the UI controller.
/// This method runs the main loop of the UI controller.
/// The main thread should handle event polling and window updates. => Call this method only with the main thread.
void UiController::loop(){
    std::cout << "Starting UiController loop..." << std::endl;
    while(window.isOpen()){
        if (shouldQuit) {
            window.close();
            break;
        }

        sf::View view = window.getView();

        if (!customCursorInitialized && managersLoaded.load()) {
            initCustomCursor();
        }

        if (!panelsInitialized && managersLoaded.load()) {
            panels["title"] = new TitlePanel(*this);
            panels["connection"] = new ConnectionPanel(*this);
            panels["lobbylist"] = new LobbylistPanel(*this);
            panels["lobby"] = new LobbyPanel(*this);
            panels["panel2"] = new Panel2(*this);
            panels["settings"] = new SettingsPanel(*this);
            panels["credits"] = new CreditsPanel(*this);
            panels["game"] = new GamePanel(*this);
            panels["debuggame"] = new DebugGamePanel(*this);


            panelsInitialized = true;
            assetsLoaded.store(true);

            std::cout << "Panels initialized." << std::endl;
        }

        //TODO what view do we wanna use?
        resizeView_fixed_ratio(window, view);
        //resize_fixed(window, view, 800, 600);
        
        
        window.setView(view);

        //switch panels if requested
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
            currentPanel->handle_event(event, window);
        }

        processMessages();

        currentPanel->tick();
        currentPanel->draw(window);
        drawNotification(window);

        window.display();
    }

    if (networkClient) {
        networkClient->disconnectServer();
    }
}

// tick to handle all messages in the message handler queue
/// @brief Processes incoming messages from the network client.
void UiController::processMessages() const
{
    if (!networkClient) return;

    networkClient->getMessageHandler().handleMessages();
}

// TODO: update panels based on game state samuel: seems to not be necessary
// TODO: we'll update the game panel directly
/// @brief Updates the UI controller based on the game state.
/// @param gs The current game state.
void UiController::updateFromGameState(const GameState& gs) {

}

// TODO: update player data and panels based on private state
// TODO: samuel: same as above
/// @brief Updates the UI controller based on the private state.
/// @param ps The private state in JSON format.
void UiController::updateFromPrivateState(const nlohmann::json& ps) {

}

/**
* @brief Displays a notification on the screen.
* @param text The notification text to display.
*/
void UiController::displayNotification(const std::string& text) {
    notificationText = text;
    clock.restart();
    notificationShown = true;
}

/**
* @brief Draws the notification on the screen.
* @param window The SFML render window.
*/
void UiController::drawNotification(sf::RenderWindow& window) {
    if (!notificationShown) return;

    float time = clock.getElapsedTime().asSeconds();

    if (time > notificationDuration)
    {
        notificationShown = false;
        return;
    }

    // draw notifcation
    if (const sf::Font* ft = fontManager.getFont(fontManager.getIdFromFilename("PassionOne-Regular.ttf"))) {
        sf::Text text(*ft); // a font is required to make a text object
        text.setString(notificationText);
        text.setCharacterSize(70); // in pixels, not points!
        text.setFillColor(notificationColor);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.f,
               textBounds.position.y + textBounds.size.y / 2.f});
        //float x = (window.getView().getSize().x - textBounds.size.x) / 2.f - textBounds.position.x;
        text.setPosition({960, 80});

        // fade out
        float alpha = 255.f * std::max(0.f, 1.f - (time / notificationDuration));
        sf::Color c = text.getFillColor();
        c.a = static_cast<uint8_t>(alpha);
        text.setFillColor(c);
        sf::Color cOut = sf::Color::Black;
        cOut.a = static_cast<uint8_t>(alpha);
        text.setOutlineColor(cOut);
        text.setOutlineThickness(5.f);

        window.draw(text);
    }
}

/**
* @brief Sets the color of the notification text.
* @param color The color to set for the notification text.
*/
void UiController::setNotificationColor(sf::Color color) {
    notificationColor = color;
}


//set next panel to switch to (will switch at start of next loop)
/**
* @brief Switches to the specified panel.
* @param panelName The name of the panel to switch to.
*/
void UiController::switchToPanel(const std::string& panelName){
    auto it = panels.find(panelName);
    if(it != panels.end()){
        nextPanel = it->second;
        std::cout << "Switched to panel: " << panelName << std::endl;
    } else {
        std::cerr << "Panel not found: " << panelName << std::endl;
    }
}

/**
* @brief Retrieves a panel by its name.
* @param panelName The name of the panel to retrieve.
* @return Pointer to the requested panel, or nullptr if not found.
*/
Panel* UiController::getPanel(const std::string& panelName) {
    auto it = panels.find(panelName);

    if(it != panels.end()) {
        return it->second;
    }
    return nullptr;
}