#pragma once

#include <vector>
#include <optional>
#include <algorithm>
#include "panel.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include "client/panels/button.h"
#include <SFML/Graphics.hpp>

/* Initial version of game panel for testing tile movement and grid system
 */

class GamePanel : public Panel {
    public:
        GamePanel(UiController& uiController);
        virtual ~GamePanel();

        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
        void on_enter() override;
        void on_exit() override;

    private:
        std::unique_ptr<Button> returnButton;

        sf::Vector2f gridPos;
        sf::Vector2f gridSize;
        int cols;
        int rows;
        float slotSize;
        float minSlotSize;

        std::vector<rummikub::common::TableSet> tableSets;

        bool moving = false;
        rummikub::common::Tile movingTile;
        std::optional<sf::Sprite> movingSprite;
        sf::Vector2f movingOffset;

        sf::Vector2f spawnSlot;


        sf::Vector2i getSlot(const sf::Vector2f& p) const;
        sf::FloatRect slotBounds(int row, int col) const;

        void recomputeSize();

        int getTableSetIndexAt(int row, int col, int &outIndexInSet) const;
        void placeTileAt(int row, int col, const rummikub::common::Tile& tile);
        void removeTileFromSet(int setIdx, int indexInSet);

        void ensureSpace(int col);
        void shrinkSpace();
};