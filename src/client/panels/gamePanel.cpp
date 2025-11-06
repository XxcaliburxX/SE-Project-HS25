#include <iostream>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include "client/panels/gamePanel.h"
#include "client/panels/button.h"
#include "client/soundmanager.h"
#include "client/uiController.h"

#include <sys/stat.h>

#include "client/uiController.h"

///// HELPER FUNCTIONS AND STRUCTS /////

struct RowNode {
    std::string id;
    std::vector<rummikub::common::Tile> tiles;
    int start;
    int row;
};

sf::Vector2i GamePanel::getSlot(const sf::Vector2f& p) const {
    sf::Vector2f localPos = p - gridPos;

    int col = int(std::floor(localPos.x / slotSize));
    int row = int(std::floor(localPos.y / slotSize));

    return sf::Vector2i(row, col);
}

sf::FloatRect GamePanel::slotBounds(int row, int col) const {
    float width = slotSize;
    float height = slotSize;

    return sf::FloatRect({gridPos.x + col * slotSize, gridPos.y + row * slotSize}, {width, height});
}

int GamePanel::getTableSetIndex(int row, int col, int &outIndexInSet) const {
    for (size_t i = 0; i < tableSets.size(); i++) {
        const auto &currTs = tableSets[i];
        int rowTs = currTs.position / 100000;
        int colTs = currTs.position % 100000;
        if (row == rowTs && col >= colTs && col < colTs + static_cast<int>(currTs.tiles.size())) {
            outIndexInSet = col - colTs;
            return static_cast<int>(i);
        }
    }

    outIndexInSet = -1;
    return -1;
}

static void sortTableSets(std::vector<rummikub::common::TableSet> &sets) {
    std::sort(sets.begin(), sets.end(), [](const rummikub::common::TableSet &a, const rummikub::common::TableSet &b) {
        return a.position < b.position;
    });
}

static void normalizeRowNodes(std::vector<RowNode> &nodes) {
    // sort by start
    std::sort(nodes.begin(), nodes.end(), [](const RowNode &a, const RowNode &b){
        return a.start < b.start;
    });

    if (!nodes.empty()) {
        nodes[0].start = std::max(0, nodes[0].start);
    }

    // ensure at least one empty slot between nodes
    for (size_t i = 1; i < nodes.size(); ++i) {
        int prevEnd = nodes[i-1].start + static_cast<int>(nodes[i-1].tiles.size()) - 1;
        int minStart = prevEnd + 2;
        if (nodes[i].start < minStart) {
            nodes[i].start = minStart;
        }
    }
}

void GamePanel::ensureSpace(int col) {
    if (col >= cols) {
        cols = col + 1;
    }

    float needCols = cols * slotSize;

    if (needCols > gridSize.x) {
        float newSlotSize = gridSize.x / cols;
        if (newSlotSize >= minSlotSize) slotSize = newSlotSize;
        else slotSize = minSlotSize;
    }
}

void GamePanel::shrinkSpace() {
    int maxUsed = -1;

    for (auto &ts: tableSets){
        //int rowTs = ts.position / 100000;
        int colTs = ts.position % 100000;
        maxUsed = std::max(maxUsed, colTs + static_cast<int>(ts.tiles.size()));
    }
    if (maxUsed < cols - 3 && cols > 13) {
        cols = std::max(13, maxUsed + 3);
        float newSlotSize = gridSize.x / cols;
        if (newSlotSize >= minSlotSize) slotSize = newSlotSize;
    }
}

void GamePanel::recomputeSize() {
    float newSlotSize = gridSize.x / cols;
    if (newSlotSize >= minSlotSize) {
        slotSize = newSlotSize;
    } else {
        slotSize = minSlotSize;
    }
}

static inline float adjustTileSize(const sf::Texture* texture, float slotSize) {
    if (!texture) return 1.f;

    float width = static_cast<float>(texture->getSize().x);
    float height = static_cast<float>(texture->getSize().y);

    if (width <= 0.f || height <= 0.f) return 1.f;

    float occupied  = slotSize * 0.99f;
    float newX = occupied / width;
    float newY = occupied / height;

    return std::min(newX, newY);
}


void GamePanel::removeTile(int setIdx, int indexInSet) {
    if (setIdx < 0 || setIdx >= static_cast<int>(tableSets.size())) return;
    if (indexInSet < 0 || indexInSet >= static_cast<int>(tableSets[setIdx].tiles.size())) return;

    auto currTs = tableSets[setIdx];

    std::vector<rummikub::common::Tile> leftTiles(currTs.tiles.begin(), currTs.tiles.begin() + indexInSet);
    std::vector<rummikub::common::Tile> rightTiles;

    if (indexInSet + 1 <= static_cast<int>(currTs.tiles.size()) - 1) {
        rightTiles = std::vector<rummikub::common::Tile>(currTs.tiles.begin() + indexInSet + 1, currTs.tiles.end());
    }

    int rowTs = currTs.position / 100000;
    int colTs = currTs.position % 100000;

    // split left
    if (!leftTiles.empty()) {
        tableSets[setIdx].tiles = leftTiles;
    } else {
        tableSets.erase(tableSets.begin() + setIdx);
    }

    // split right
    if (!rightTiles.empty()) {
        rummikub::common::TableSet rightTs;

        rightTs.id = currTs.id + "_r";
        rightTs.tiles = rightTiles;
        rightTs.position = rowTs * 100000 + (colTs + indexInSet + 1);
        rightTs.type = currTs.type;

        int insertP = std::min(setIdx + 1, static_cast<int>(tableSets.size()));
        tableSets.insert(tableSets.begin() + insertP, rightTs);
    }

    sortTableSets(tableSets);
}

void GamePanel::placeTile(int row, int col, const rummikub::common::Tile& tile) {
    if (row < 0 || row >= rows) return;
    if (col < 0) col = 0;

    ensureSpace(col + 8);

    // build nodes that belong to this row from current table set
    std::vector<RowNode> nodes;
    for (const auto &ts : tableSets) {
        int r = ts.position / 100000;
        if (r != row) continue;

        RowNode n;
        n.id = ts.id;
        n.tiles = ts.tiles;
        n.start = ts.position % 100000;
        n.row = r;

        nodes.push_back(std::move(n));
    }

    std::sort(nodes.begin(), nodes.end(), [](const RowNode &a, const RowNode &b){
        return a.start < b.start;
    });

    int containingIdx = -1;

    for (size_t i = 0; i < nodes.size(); i++) {
        int s = nodes[i].start;
        int e = s + static_cast<int>(nodes[i].tiles.size()) - 1;

        if (col >= s && col <= e) {
            containingIdx = static_cast<int>(i);
            break;
        }
    }

    auto findLeftNeighborIdx = [&](int atCol)->int {
        for (int i = static_cast<int>(nodes.size()) - 1; i >= 0; i--) {
            int s = nodes[i].start;
            int e = s + static_cast<int>(nodes[i].tiles.size()) - 1;

            if (e == atCol - 1) return i;
            if (e < atCol - 1) break; // nodes sorted - no need to continue left
        }
        return -1;
    };

    auto findRightNeighborIdx = [&](int atCol)->int {
        for (size_t i = 0; i < nodes.size(); ++i) {
            int s = nodes[i].start;
            if (s == atCol + 1) return static_cast<int>(i);
            if (s > atCol + 1) break;
        }
        return -1;
    };

    // scenario 1: slot is empty
    if (containingIdx < 0) {
        int leftIdx = findLeftNeighborIdx(col);
        int rightIdx = findRightNeighborIdx(col);

        // no neighbors
        if (leftIdx < 0 && rightIdx < 0) {
            RowNode newNode;
            newNode.id = "set_" + tile.id;
            newNode.tiles = {tile};
            newNode.start = col;
            newNode.row = row;
            nodes.push_back(std::move(newNode));
        }
        // left neighbor
        else if (leftIdx >= 0 && rightIdx < 0) {
            nodes[leftIdx].tiles.push_back(tile);
        }
        // right neighbor
        else if (leftIdx < 0 && rightIdx >= 0) {
            nodes[rightIdx].tiles.insert(nodes[rightIdx].tiles.begin(), tile);
            nodes[rightIdx].start = col;
        }
        // both neighbors, move them away
        else {
            nodes[leftIdx].start = std::max(0, nodes[leftIdx].start - 1);
            nodes[rightIdx].start = nodes[rightIdx].start + 1;

            RowNode mid;
            mid.id = "set_" + tile.id;
            mid.tiles = {tile};
            mid.start = col;
            mid.row = row;
            nodes.push_back(std::move(mid));
        }


        normalizeRowNodes(nodes);

        // rebuild table
        std::vector<rummikub::common::TableSet> remaining;
        for (const auto &ts : tableSets) {
            int r = ts.position / 100000;
            if (r != row) remaining.push_back(ts);
        }

        for (const auto &n : nodes) {
            rummikub::common::TableSet ts;
            ts.id = n.id;
            ts.tiles = n.tiles;
            ts.position = n.row * 100000 + n.start;
            ts.type = rummikub::common::TableSetType::GROUP;
            remaining.push_back(ts);
        }

        tableSets.swap(remaining);
        ensureSpace(col + 1);
        shrinkSpace();
        sortTableSets(tableSets);
        return;
    }

    // scenario 2: slot is occupied
    RowNode orig = nodes[containingIdx];

    int localIndex = col - orig.start;
    if (localIndex < 0) localIndex = 0;
    if (localIndex >= static_cast<int>(orig.tiles.size())) localIndex = static_cast<int>(orig.tiles.size()) - 1;

    std::vector<rummikub::common::Tile> leftTiles;
    if (localIndex > 0) leftTiles.assign(orig.tiles.begin(), orig.tiles.begin() + localIndex);

    std::vector<rummikub::common::Tile> rightTiles;
    rightTiles.assign(orig.tiles.begin() + localIndex, orig.tiles.end());

    std::vector<RowNode> newNodes;
    for (size_t i = 0; i < nodes.size(); i++) {
        if (static_cast<int>(i) == containingIdx) continue; // skip original
        newNodes.push_back(nodes[i]);
    }

    if (!leftTiles.empty()) {
        RowNode leftN;
        leftN.id = orig.id + "_l";
        leftN.tiles = leftTiles;
        leftN.start = std::max(0, orig.start - 1);
        leftN.row = row;
        newNodes.push_back(std::move(leftN));
    }

    RowNode midN;
    midN.id = "set_" + tile.id;
    midN.tiles = {tile};
    midN.start = col;
    midN.row = row;
    newNodes.push_back(std::move(midN));

    if (!rightTiles.empty()) {
        RowNode rightN;
        rightN.id = orig.id + "_r";
        rightN.tiles = rightTiles;
        rightN.start = col + 2;
        rightN.row = row;
        newNodes.push_back(std::move(rightN));
    }

    normalizeRowNodes(newNodes);

    // rebuild table
    std::vector<rummikub::common::TableSet> remaining;
    for (const auto &ts : tableSets) {
        int r = ts.position / 100000;
        if (r != row) remaining.push_back(ts);
    }

    for (const auto &n : newNodes) {
        rummikub::common::TableSet ts;
        ts.id = n.id;
        ts.tiles = n.tiles;
        ts.position = n.row * 100000 + n.start;
        ts.type = rummikub::common::TableSetType::GROUP;
        remaining.push_back(ts);
    }

    tableSets.swap(remaining);
    ensureSpace(col + 1);
    shrinkSpace();
    sortTableSets(tableSets);
}

///// END OF HELPER SECTION /////

GamePanel::GamePanel(UiController& ui): Panel(ui) {
    returnButton = std::make_unique<Button>(150, 1000, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "pen-click.mp3", "Return", [&]() {
        uiController.switchToPanel("title");
    }, uiController);

    gridSize = sf::Vector2f(1200.f, 300.f);
    gridPos = sf::Vector2f( (1920.f - gridSize.x) / 2.f, (1080.f - gridSize.y) / 2.f );
    cols = 13;
    rows = 6;
    slotSize = 96.f;
    minSlotSize = 48.f;
    spawnSlot = sf::Vector2f(gridPos.x - 200.f, gridPos.y + 20.f);
}

GamePanel::~GamePanel() {}

void GamePanel::on_enter() {
    std::cout << "Entering Game" << std::endl;
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
}

void GamePanel::on_exit() {
    std::cout << "Exiting GamePanel" << std::endl;
}

void GamePanel::tick() {
    returnButton->tick();

    recomputeSize();
}

void GamePanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    // draw background image
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("title_background.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }

    returnButton->draw(window);

    // draw grid background
    sf::Vector2f renderGridSize(cols * slotSize, rows * slotSize);

    sf::RectangleShape bgGrid(renderGridSize);
    bgGrid.setPosition(gridPos);
    bgGrid.setFillColor(sf::Color(40, 40, 40));
    window.draw(bgGrid);

    // draw slots
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            sf::FloatRect sb = slotBounds(r, c);
            sf::RectangleShape rect(sf::Vector2f(sb.size.x - 4.f, sb.size.y - 4.f));
            rect.setPosition({sb.position.x + 2.f, sb.position.y + 2.f});
            rect.setFillColor(sf::Color(80, 80, 80));
            window.draw(rect);
        }
    }

    
    // highlight nearest slots when moving tile
    if (moving && movingSprite.has_value()) {
        sf::Vector2f centerSprite = movingSprite->getPosition();
        int highlightRow = -1;
        int highlightColumn = -1;

        if (centerSprite.x != 0 || centerSprite.y != 0) {
            auto spriteGb = movingSprite->getGlobalBounds();
            auto nearestSlot = getSlot(centerSprite + sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f));
            highlightRow = nearestSlot.x;
            highlightColumn = nearestSlot.y;

            if (highlightRow < 0) highlightRow = 0;
            if (highlightRow >= rows) highlightRow = rows - 1;

            if (highlightColumn < 0) highlightColumn = 0;
            if (highlightColumn >= cols) highlightColumn = cols - 1;
        }

        if (highlightRow >= 0) {
            // main slot highlight
            sf::FloatRect mainSlot = slotBounds(highlightRow, highlightColumn);

            sf::RectangleShape mainSquare(sf::Vector2f(mainSlot.size.x - 4.f, mainSlot.size.y - 4.f));
            mainSquare.setPosition({mainSlot.position.x + 2.f, mainSlot.position.y + 2.f});
            mainSquare.setFillColor(sf::Color(255, 255, 255, 200));
            window.draw(mainSquare);

            // neighbor slots highlight
            const int rowPos[4] = {-1, 1, 0, 0};
            const int colPos[4] = {0, 0, -1, 1};

            for (int k = 0; k < 4; k++) {
                int currRow = highlightRow + rowPos[k];
                int currCol = highlightColumn + colPos[k];

                if (currRow >= 0 && currRow < rows && currCol >= 0 && currCol < cols) {
                    sf::FloatRect currSlot = slotBounds(currRow,currCol);
                    sf::RectangleShape slotSquare(sf::Vector2f(currSlot.size.x - 6.f, currSlot.size.y - 6.f));
                    slotSquare.setPosition({currSlot.position.x + 3.f, currSlot.position.y + 3.f});
                    slotSquare.setFillColor(sf::Color(255, 255, 255, 90));
                    window.draw(slotSquare);
                }
            }
        }
    }

    // draw table
    for (size_t i = 0; i < tableSets.size(); i++) {
        const auto &currTs = tableSets[i];

        // encode position
        int rowTs = currTs.position / 100000;
        int colTs = currTs.position % 100000;

        for (size_t j = 0; j < currTs.tiles.size(); j++) {
            if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
                sf::Sprite tileSprite(*texture);

                float scale = adjustTileSize(texture, slotSize);
                tileSprite.setScale({scale, scale});

                sf::FloatRect spriteGb = tileSprite.getGlobalBounds();

                sf::FloatRect currSlot = slotBounds(rowTs, colTs + static_cast<int>(j));

                float px = currSlot.position.x + (currSlot.size.x - spriteGb.size.x) / 2.f;
                float py = currSlot.position.y + (currSlot.size.y - spriteGb.size.y) / 2.f;
                tileSprite.setPosition({px, py});

                window.draw(tileSprite);
            }
        }
    }

    // draw spawn slot
    sf::Font const* font = uiController.fontManager.getFont(uiController.fontManager.getIdFromFilename("MuseoModerno-Bold.ttf"));
    sf::Text spawnTxt(*font); // a font is required to make a text object
    spawnTxt.setString("Press SPACE");
    spawnTxt.setCharacterSize(18);
    spawnTxt.setPosition({spawnSlot.x, spawnSlot.y - 24.f});
    window.draw(spawnTxt);

    // spawn tile
    {
        if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
            float scale = adjustTileSize(texture, slotSize);
            sf::Sprite spawnSprite(*texture);

            float textureX = static_cast<float>(texture->getSize().x);
            float textureY = static_cast<float>(texture->getSize().y);

            // set origin to middle of texture
            spawnSprite.setOrigin({textureX / 2.f, textureY / 2.f});

            spawnSprite.setScale({scale, scale});

            sf::FloatRect spriteGb = spawnSprite.getGlobalBounds();

            spawnSprite.setPosition({ spawnSlot.x, spawnSlot.y + spriteGb.size.y / 2.f + 10.f});

            window.draw(spawnSprite);
        }
    }

    // draw moving tile
    if (moving && movingSprite.has_value()) {
        window.draw(*movingSprite);
    }
}

void GamePanel::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (event.is<sf::Event::KeyPressed>()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Space) {
                // spawn new tile
                rummikub::common::Tile t;
                t.id = "j_" + std::to_string(std::rand());
                t.number = 0;
                t.color = rummikub::common::TileColor::NONE;
                t.isRack = true;
                t.isJoker = true;
                t.value = 30;

                moving = true;
                movingTile = t;

                // spawn tile at spawn slot
                if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
                    float scale = adjustTileSize(texture, slotSize);
                    movingSprite.emplace(*texture);
                    movingSprite->setScale({scale, scale});

                    sf::FloatRect spriteGb = movingSprite->getGlobalBounds();

                    movingSprite->setPosition({ spawnSlot.x - spriteGb.size.x / 2.f, spawnSlot.y - spriteGb.size.y / 2.f });
                    movingOffset = sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f);
                }
            }
        }
    } else if (event.is<sf::Event::MouseButtonPressed>()) {
        if (const auto* key = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (key->button == sf::Mouse::Button::Left) {
                sf::View view = window.getView();
                sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                sf::Vector2f mousePos = window.mapPixelToCoords(pixelPos, view);

                // check if clicking on a tile in the table
                bool picked = false;

                for (size_t i = 0; i < tableSets.size() && !picked; i++) {
                    const auto &currTs = tableSets[i];
                    int rowTs = currTs.position / 100000;
                    int colTs = currTs.position % 100000;

                    for (size_t j = 0; j < currTs.tiles.size(); j++) {
                        sf::FloatRect currSlot = slotBounds(rowTs, colTs + static_cast<int>(j));
                        if (currSlot.contains(mousePos)) {
                            // pick up tile, remove from set and move
                            rummikub::common::Tile t = currTs.tiles[j];

                            removeTile(static_cast<int>(i), static_cast<int>(j));

                            moving = true;

                            movingTile = t;

                            if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
                                float scale = adjustTileSize(texture, slotSize);
                                movingSprite.emplace(*texture);
                                movingSprite->setScale({scale, scale});

                                sf::FloatRect spriteGb = movingSprite->getGlobalBounds();

                                movingSprite->setPosition(mousePos - sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f));
                                movingOffset = mousePos - movingSprite->getPosition();
                            }

                            picked = true;
                            break;
                        }
                    }
                }

                // check if clicking spawn
                /*if (!picked) {
                    sf::FloatRect spawnSquare({spawnSlot.x, spawnSlot.y}, {64.f, 64.f});
                    if (spawnSquare.contains(mousePos)) {
                        // spawn new tile
                        rummikub::common::Tile t;
                        t.id = "j_" + std::to_string(std::rand());
                        t.number = 0;
                        t.color = rummikub::common::TileColor::NONE;
                        t.isRack = true;
                        t.isJoker = true;
                        t.value = 30;

                        moving = true;
                        movingTile = t;

                        if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("joker_tile.png"))) {
                            movingSprite.emplace(*texture);
                            movingSprite->setScale({0.1f, 0.1f});

                            sf::FloatRect spriteGb = movingSprite->getGlobalBounds();

                            movingSprite->setPosition(mousePos - sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f));
                            movingOffset = mousePos - movingSprite->getPosition();
                        }
                    }
                }*/
            }
        }
        // dragging
    } else if (event.is<sf::Event::MouseMoved>()) {
        if (moving && movingSprite.has_value()) {
            sf::View view = window.getView();
            sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos = window.mapPixelToCoords(pixelPos, view);

            movingSprite->setPosition(mousePos - movingOffset);
        }
    } else if (event.is<sf::Event::MouseButtonReleased>()) {
        if (const auto* key = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (key->button == sf::Mouse::Button::Left && moving) {
                sf::View view = window.getView();
                sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                sf::Vector2f mousePos = window.mapPixelToCoords(pixelPos, view);

                // if inside grid, snap to nearest slot
                sf::Vector2f renderGridSize(cols * slotSize, rows * slotSize);
                sf::FloatRect gridSquare(gridPos, renderGridSize);

                sf::FloatRect spriteGb = movingSprite->getGlobalBounds();
                sf::Vector2f spriteCenter = movingSprite->getPosition() + sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f);

                if (gridSquare.contains(spriteCenter)) {
                    auto gridSlot = getSlot(spriteCenter);
                    int row = gridSlot.x;
                    int col = gridSlot.y;

                    if (row < 0) row = 0;
                    if (row >= rows) row = rows - 1;

                    if (col < 0) col = 0;

                    placeTile(row, col, movingTile);
                } else {
                    // dropped outside grid, do nothing
                }
                moving = false;
                movingSprite.reset();
            }
        }
    }

    returnButton->handle_event(event, window);
}