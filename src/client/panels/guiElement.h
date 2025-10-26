#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Graphics/RenderWindow.hpp>

class GuiElement{
public:
    virtual ~GuiElement() = default;
    virtual void tick() = 0;
    virtual void draw(sf::RenderWindow& window) = 0;
    virtual void handle_event(const sf::Event& event, sf::RenderWindow& window) = 0;
};