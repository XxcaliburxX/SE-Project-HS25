#pragma once
#include "client/panels/button.h"

#include "client/panels/panel.h"

/**
* @file creditsPanel.h
* @class CreditsPanel
* @brief Declaration of the CreditsPanel class for displaying game credits.
*/

class CreditsPanel : public Panel {
private:
    /// @brief Button to return to the main menu.
    std::unique_ptr<Button> returnButton;

    /// @brief Test button for additional functionality (if needed).
    std::unique_ptr<Button> testButton;

    /// @brief intro text counter.
    int intro_text = 0;

    /// @brief Text content for the credits.
    std::string text;

    /// @brief Current animation state.
    int animation = 0;

    /// @brief Timer for managing animation progress.
    float animation_timer = 0;

    /// @brief Start time for the current animation.
    unsigned long start_time_animation = 0;

    /// @brief Duration of the animation in milliseconds.
    int animation_duration = 4000;

    /// @brief Flag indicating if an image is currently being shown.
    bool showingImage = false;

    /// @brief Current image being displayed.
    std::string currImage;

    /// @brief Animation state for the image.
    size_t imageAnimation = 0;

public:

    /// @brief Constructor for the CreditsPanel class.
    /// @param uiController Reference to the UI controller for resource management.
    CreditsPanel(UiController& uiController);

    /// @brief Updates the credits panel state.
    void tick() override;

    /// @brief Renders the credits panel on the given window.
    /// @param window Reference to the SFML render window.
    void draw(sf::RenderWindow& window) override;

    /**
    * @brief Handles SFML events for the credits panel.
    * @param event The SFML event to handle.
    * @param window Reference to the SFML render window for coordinate mapping.
    */
    void handle_event(const sf::Event& event, sf::RenderWindow& window) override;

    /// @brief Called when entering the credits panel.
    void on_enter() override;

    /// @brief Called when exiting the credits panel.
    void on_exit() override;
};