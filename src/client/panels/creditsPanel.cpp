#include "client/panels/creditsPanel.h"
#include "SFML/Graphics/Color.hpp"
#include "SFML/System/Angle.hpp"
#include "client/panels/button.h"
#include "client/soundmanager.h"
#include "client/uiController.h"
#include <stdlib.h>
#include <functional>
#include <iostream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cmath>

/**
* @file creditsPanel.cpp
* @brief Implements the CreditsPanel class for displaying game credits.
*/

static const std::string names[] = {"Filip Cvijanovic", "Lina De Windt", "Ian Ganz", "Samuel Gomes Lopes", "Lea Meissner", "Ricardo Monteiro Bastos"};
static const std::string roles[] = {"Project Manager", "Lead Developer", "Game Designer", "Backend Developer", "Artist", "QA Tester"};
static const std::string startmessages[] = {"Thank you for playing our game!", "We hope you enjoyed it!",
    "Hear it from the experts:", "PixelPulse, 9 out of 10: \n A dazzling achievement in \n tile design and atmosphere.",
    "GameBeacon, 95 out of 100: \n An unforgettable journey that \n raises the bar for \n tile-based games.",
    "PlayScope, 5 out of 5: \n Utterly immersive; \n every tile feels handcrafted.",
    "NextLevel Reviews, 10 out of 10: \n A modern classic that \n will be remembered for years.",
    "Arcadia Herald, A+: \n Stunning tile visuals \n and near-perfect pacing.",
    "Controller Chronicle, 4.5 out of 5: \n Sharp, clever, and \n exceptionally polished tiles.",
    "IndieForge, 9.5 out of 10: \n Ambitious, heartfelt, and \n remarkably original tiles.",
    "Questline Quarterly, 92 out of 100: \n A masterclass in \n player-driven tile storytelling.",
    "RetroGrid, 8.8 out of 10: \n Bold tile design choices \n that pay off beautifully.",
    "FrameRate Faculty, 4 out of 4: \n An artistic triumph \n from tile to tile.",
    "Binary Bazaar, 94 out of 100: \n A technical and emotional \n high point for the tile community.",
    "Lantern Play, Editors Choice: \n A luminous, essential experience \n for any tile lovers.",


    "Credits to all involved!"};

static const std::string images[] = {
    "tile_b1.png",
    "tile_b2.png",
    "tile_b3.png",
    "tile_b4.png",
    "tile_b5.png",
    "tile_b6.png",
    "tile_b7.png",
    "tile_b8.png",
    "tile_b9.png",
    "tile_b10.png",
    "tile_b11.png",
    "tile_b12.png",
    "tile_b13.png",
    "tile_bomb.png",
    "tile_c1.png",
    "tile_c2.png",
    "tile_c3.png",
    "tile_c4.png",
    "tile_c5.png",
    "tile_c6.png",
    "tile_c7.png",
    "tile_c8.png",
    "tile_c9.png",
    "tile_c10.png",
    "tile_c11.png",
    "tile_c12.png",
    "tile_c13.png",
    "tile_gold_b1.png",
    "tile_gold_b2.png",
    "tile_gold_b3.png",
    "tile_gold_b4.png",
    "tile_gold_b5.png",
    "tile_gold_b6.png",
    "tile_gold_b7.png",
    "tile_gold_b8.png",
    "tile_gold_b9.png",
    "tile_gold_b10.png",
    "tile_gold_b11.png",
    "tile_gold_b12.png",
    "tile_gold_b13.png",
    "tile_joker_b.png",
    "tile_joker_r.png",
    "tile_lock.png",
    "tile_loop_b.png",
    "tile_loop_c.png",
    "tile_loop_r.png",
    "tile_loop_y.png",
    "tile_poison_b1.png",
    "tile_poison_b2.png",
    "tile_poison_b3.png",
    "tile_poison_b4.png",
    "tile_poison_b5.png",
    "tile_poison_b6.png",
    "tile_poison_b7.png",
    "tile_poison_b8.png",
    "tile_poison_b9.png",
    "tile_poison_b10.png",
    "tile_poison_b11.png",
    "tile_poison_b12.png",
    "tile_poison_b13.png",
    "tile_poison_c1.png",
    "tile_poison_c2.png",
    "tile_poison_c3.png",
    "tile_poison_c4.png",
    "tile_poison_c5.png",
    "tile_poison_c6.png",
    "tile_poison_c7.png",
    "tile_poison_c8.png",
    "tile_poison_c9.png",
    "tile_poison_c10.png",
    "tile_poison_c11.png",
    "tile_poison_c12.png",
    "tile_poison_c13.png",
    "tile_poison_r1.png",
    "tile_poison_r2.png",
    "tile_poison_r3.png",
    "tile_poison_r4.png",
    "tile_poison_r5.png",
    "tile_poison_r6.png",
    "tile_poison_r7.png",
    "tile_poison_r8.png",
    "tile_poison_r9.png",
    "tile_poison_r10.png",
    "tile_poison_r11.png",
    "tile_poison_r12.png",
    "tile_poison_r13.png",
    "tile_poison_y1.png",
    "tile_poison_y2.png",
    "tile_poison_y3.png",
    "tile_poison_y4.png",
    "tile_poison_y5.png",
    "tile_poison_y6.png",
    "tile_poison_y7.png",
    "tile_poison_y8.png",
    "tile_poison_y9.png",
    "tile_poison_y10.png",
    "tile_poison_y11.png",
    "tile_poison_y12.png",
    "tile_poison_y13.png",
    "tile_r1.png",
    "tile_r2.png",
    "tile_r3.png",
    "tile_r4.png",
    "tile_r5.png",
    "tile_r6.png",
    "tile_r7.png",
    "tile_r8.png",
    "tile_r9.png",
    "tile_r10.png",
    "tile_r11.png",
    "tile_r12.png",
    "tile_r13.png",
    "tile_subjoker_1.png",
    "tile_subjoker_2.png",
    "tile_subjoker_3.png",
    "tile_subjoker_4.png",
    "tile_subjoker_5.png",
    "tile_subjoker_6.png",
    "tile_subjoker_7.png",
    "tile_subjoker_8.png",
    "tile_subjoker_9.png",
    "tile_subjoker_10.png",
    "tile_subjoker_11.png",
    "tile_subjoker_12.png",
    "tile_subjoker_13.png",
    "tile_y1.png",
    "tile_y2.png",
    "tile_y3.png",
    "tile_y4.png",
    "tile_y5.png",
    "tile_y6.png",
    "tile_y7.png",
    "tile_y8.png",
    "tile_y9.png",
    "tile_y10.png",
    "tile_y11.png",
    "tile_y12.png",
    "tile_y13.png",
    //"startup_image2.jpeg",
    //"Filip.png",
    //"meme.jpg",
    //"meme2.png",
    //"Switch_Slider.png"
};
static const size_t numImages = std::size(images);

/// @struct Animation_state
/// @brief Represents the state of an animation at a given time.
struct Animation_state {
    float x;
    float y;
    float rotation;
    float size;
    sf::Color color;
};

/**
* @brief Various animation functions returning Animation_state based on time t.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state static_animation(float t){
    float x = 0.5;
    float y = 0.5;
    float rotation = 0;
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Various animation functions returning Animation_state based on time t.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state rotation_animation(float t){
    float x = 0.5;
    float y = 0.5;
    float rotation = t * 360;
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Various animation functions returning Animation_state based on time t.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state sine_wave_animation(float t){
    float x = (t*1.5)-0.25;                     // moves from left (0) to right (1)
    float y = 0.5 + 0.25 * sin(t * 2 * 3.14159 * 2); // sine wave in y
    float rotation = 0;
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Various animation functions returning Animation_state based on time t.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state pulsing_animation(float t){
    float x = 0.5;
    float y = 0.5;
    float rotation = 0;
    float size = 0.1 + 0.05 * sin(t * 2 * 3.14159 * 2); // pulsates in size
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Circle moving in a circular path.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state circular_animation(float t){
    float radius = 0.25;
    float x = 0.5 + radius * cos(t * 2 * 3.14159);
    float y = 0.5 + radius * sin(t * 2 * 3.14159);
    float rotation = t * 360;       // rotates while moving
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}
    
/**
* @brief Bouncing up and down animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state bouncing_animation(float t){
    float x = 0.5;
    float y = 0.5 + 0.25 * abs(sin(t * 2 * 3.14159 * 2)); // bounces up and down
    float rotation = 0;
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}
 
/**
* @brief Rotating in place with color cycling animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state color_rotation_animation(float t){
    float x = 0.5;
    float y = 0.5;
    float rotation = t * 360;
    float size = 0.1;
    unsigned char r = (unsigned char)(sin(t * 2 * 3.14159) * 127 + 128);
    unsigned char g = (unsigned char)(sin(t * 2 * 3.14159 + 2.094) * 127 + 128);
    unsigned char b = (unsigned char)(sin(t * 2 * 3.14159 + 4.188) * 127 + 128);
    sf::Color color(r, g, b);
    return {x, y, rotation, size, color};
}

/**
* @brief Zig-zag left to right animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state zigzag_animation(float t){
    float x = t; // moves left to right
    float y = 0.5 + 0.25 * sin(t * 2 * 3.14159 * 4); // faster sine for zig-zag
    float rotation = 0;
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Shrinking and growing with rotation animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state pulse_rotate_animation(float t){
    float x = 0.5;
    float y = 0.5;
    float rotation = t * 360;
    float size = 0.1 + 0.05 * sin(t * 2 * 3.14159 * 2); // pulsating
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Spiral moving out from center animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state spiral_animation(float t){
    float angle = t * 2 * 3.14159 * 2;
    float radius = 0.25 * t; // grows over time
    float x = 0.5 + radius * cos(angle);
    float y = 0.5 + radius * sin(angle);
    float rotation = t * 720; // spins faster
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Random wiggly movement animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state wiggly_animation(float t){
    float x = 0.7 + 0.2 * sin(t * 2 * 3.14159 * 3 + 1.0);
    float y = 0.5 + 0.2 * sin(t * 2 * 3.14159 * 5 + 2.0);
    float rotation = t * 180;
    float size = 0.1 + 0.03 * sin(t * 2 * 3.14159 * 4);
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Parabolic jump from left to right animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state parabola_animation(float t){
    float x = t;                    // left to right
    float y = 0.5 + 0.25 * 4 * (t - 0.5) * (t - 0.5) + 0.25; // parabola peak at t=0.5
    float rotation = 0;
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Parabolic jump with rotation animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state parabola_rotate_animation(float t){
    float x = t;
    float y = 0.6 + 0.25 * 4 * (t - 0.5) * (t - 0.5) + 0.25;
    float rotation = t * 720;       // spins while flying
    float size = 0.1;
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Parabolic jump with pulsing size animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state parabola_pulse_animation(float t){
    float x = t;
    float y = 0.5 + 0.25 * 4 * (t - 0.5) * (t - 0.5) + 0.25;
    float rotation = 0;
    float size = 0.1 + 0.05 * sin(t * 2 * 3.14159 * 4); // pulsing during flight
    sf::Color color = sf::Color::White;
    return {x, y, rotation, size, color};
}

/**
* @brief Parabolic jump with color cycling animation.
* @param t Normalized time parameter (0.0 to 1.0).
*/
Animation_state parabola_color_animation(float t){
    float x = t;
    float y = 0.5 + 0.25 * 4 * (t - 0.5) * (t - 0.5) + 0.25;
    float rotation = 0;
    float size = 0.1;
    unsigned char r = (unsigned char)(sin(t * 2 * 3.14159) * 127 + 128);
    unsigned char g = (unsigned char)(sin(t * 2 * 3.14159 + 2.094) * 127 + 128);
    unsigned char b = (unsigned char)(sin(t * 2 * 3.14159 + 4.188) * 127 + 128);
    sf::Color color(r, g, b);
    return {x, y, rotation, size, color};
}

/// @brief Array of animation functions.
static const std::function<Animation_state(float)> animations[] = { static_animation, rotation_animation, sine_wave_animation, pulsing_animation, circular_animation, bouncing_animation, color_rotation_animation, zigzag_animation, pulse_rotate_animation, spiral_animation, wiggly_animation, parabola_animation, parabola_rotate_animation, parabola_pulse_animation, parabola_color_animation };
size_t num_animations = sizeof(animations) / sizeof(animations[0]);

/**
* @brief Constructor for the CreditsPanel class.
* @param uiController Reference to the UI controller for resource management.
*/
CreditsPanel::CreditsPanel(UiController& uiController)
    : Panel(uiController) {
    returnButton = std::make_unique<Button>(150, 1000, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "ui-click.mp3", "Return", [&]() {
        uiController.switchToPanel("title");
    }, uiController);

    testButton = std::make_unique<Button>(1730, 1000, 320, 100, sf::Vector2f(0, 0),"title_button.png",
        "ui-click.mp3", "Watch Ad", [&]() {
        uiController.switchToPanel("video");
    }, uiController);

    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

/// @brief Updates the credits panel state.
void CreditsPanel::tick() {
    returnButton->tick();
    testButton->tick();
    unsigned long current_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();

    if(start_time_animation == 0){
        start_time_animation = current_time;
        text = startmessages[0];
    }

    if (current_time - start_time_animation >= animation_duration) { // reset every 10 seconds
        if (intro_text < 16) {
            animation = 0;
            text = startmessages[intro_text];
            intro_text++;
        } else {
            animation = random() % num_animations;
            text = roles[random() % 6] + "\n" + names[random() % 6];
        }

        if (true) {
            showingImage = true;
            currImage = images[random() % numImages];
            imageAnimation = random() % num_animations;
        } else {
            showingImage = false;
        }

        start_time_animation = current_time;
    }

    animation_timer = static_cast<float>(current_time - start_time_animation) / static_cast<float>(animation_duration);
}

/// @brief Renders the credits panel on the given window.
/// @param window Reference to the SFML render window.
void CreditsPanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("newTitleBG.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    sf::RectangleShape darken(sf::Vector2f(1920.f, 1080.f));
    darken.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(darken);

    // Draw return button
    returnButton->draw(window);
    testButton->draw(window);

    if (showingImage) {
        if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename(currImage))) {
            sf::Sprite sprite(*texture);

            Animation_state imgState = animations[imageAnimation](animation_timer);

            float textureX = static_cast<float>(texture->getSize().x);
            float textureY = static_cast<float>(texture->getSize().y);

            // set origin to middle of texture
            sprite.setOrigin({textureX / 2, textureY / 2});
            sprite.setScale({imgState.size * 3, imgState.size * 3});

            const float maxWidth = 500.f;
            const float maxHeight = 500.f;

            float baseScale = std::min(maxWidth / textureX, maxHeight / textureY);

            float finalScale = baseScale;

            sprite.setScale({finalScale, finalScale});

            sprite.setRotation(sf::degrees(imgState.rotation));
            sprite.setPosition({1920.f * imgState.x, 1080.f * imgState.y});

            window.draw(sprite);
        }
    }

    //get font from font manager
    const sf::Font* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("PassionOne-Regular.ttf"));
    sf::Text txt(*font); // a font is required to make a text object
    txt.setString(this->text);

    Animation_state state = animations[animation](animation_timer);

    txt.setCharacterSize(state.size * 1080);
    txt.setPosition(sf::Vector2f(1920 * state.x, 1080 * state.y));
    txt.setOrigin(sf::Vector2f(txt.getGlobalBounds().size.x/2.f, txt.getGlobalBounds().size.y/2.f));
    txt.setRotation(sf::degrees(state.rotation));
    txt.setFillColor(state.color);

    txt.setOutlineColor(sf::Color::Black);
    txt.setOutlineThickness(8.f);

    window.draw(txt);
}

/**
* @brief Handles SFML events for the credits panel.
* @param event The SFML event to handle.
* @param window Reference to the SFML render window for coordinate mapping.
*/
void CreditsPanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    returnButton->handle_event(event, window);
    testButton->handle_event(event, window);
}

/// @brief Called when entering the credits panel.
void CreditsPanel::on_enter() {
    uiController.soundManager.stopAllMusic();
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("Heap Heap Hurray!.mp3"));

    start_time_animation = 0;
    intro_text = 0;
    animation = 0;
    animation_timer = 0.0f;

    showingImage = false;
    currImage.clear();
    imageAnimation = 0;
}

/// @brief Called when exiting the credits panel.
void CreditsPanel::on_exit() {
    // Any cleanup when exiting the credits panel
    uiController.soundManager.stopAllMusic();
}