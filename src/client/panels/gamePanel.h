#pragma once

#include <memory>
#include <vector>
#include <optional>

#include "client/panels/panel.h"
#include "client/panels/button.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include <SFML/Graphics.hpp>

/* Initial version of game panel for testing tile movement and grid system
 */

class GamePanel : public Panel {
    public:
        explicit GamePanel(UiController& uiController);
        ~GamePanel() override;

        void tick() override;
        void draw(sf::RenderWindow& window) override;
        void handle_event(const sf::Event& event, sf::RenderWindow& window) override;
        void on_enter() override;
        void on_exit() override;

    private:
        std::unique_ptr<Button> returnButton;

        std::vector<rummikub::common::TableSet> tableSets;

        sf::Vector2f gridPos;
        sf::Vector2f gridSize;
        int cols = 6;
        int rows = 13;

        // square slots
        float slotSize = 96.f;
        float minSlotSize = 48.f;

        // dynamic slots
        float slotPadding = 8.f;
        float slotWidth = slotSize;
        float slotHeight = slotSize;
        float tileScale = 1.f;


        bool moving = false;
        bool movingFromTable = false;
        int movingPrevRow = -1;
        int movingPrevCol = -1;
        rummikub::common::Tile movingTile;
        std::optional<sf::Sprite> movingSprite;
        sf::Vector2f movingOffset;


        sf::Vector2f spawnSlot;

        struct RowTs {
            std::string id;
            std::vector<rummikub::common::Tile> tiles;
            int startCol;
            int row;
        };

        void computeDimensions();

        sf::Vector2i getSlot(const sf::Vector2f& p) const;
        sf::FloatRect slotBounds(int row, int col) const;
        float adjustTileScale(const sf::Texture* texture) const;

        void drawBackground(sf::RenderWindow& window);
        void drawGrid(sf::RenderWindow& window);
        void drawTable(sf::RenderWindow& window);
        void drawHighlight(sf::RenderWindow& window);

        std::vector<RowTs> buildRowTs(int row) const;
        void rebuildTable(int row, const std::vector<RowTs>& rowSets);

        int findTileSet(const std::vector<RowTs>& rowSets, int col) const;
        int findLeftSet(const std::vector<RowTs>& rowSets, int col) const;
        int findRightSet(const std::vector<RowTs>& rowSets, int col) const;
        void adjustRowTs(std::vector<RowTs>& rowSets) const;

        void removeTile(int setIdx, int indexInTs);
        void placeTile(int row, int col, const rummikub::common::Tile& tile);

        void ensureSpace(int col);
        void shrinkSpace();
};