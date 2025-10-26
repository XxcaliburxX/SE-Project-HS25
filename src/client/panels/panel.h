#pragma once
class Panel;
#include <SFML/Graphics.hpp>
#include "client/uiController.h"

class Panel {
public:
    UiController& uiController;
    
    Panel(UiController& uiController);

    virtual ~Panel();

    // Override these in derived panels
    virtual void draw(sf::RenderWindow& window);
    virtual void handle_event(const sf::Event& event);

    virtual void on_enter();
    virtual void on_exit();
};