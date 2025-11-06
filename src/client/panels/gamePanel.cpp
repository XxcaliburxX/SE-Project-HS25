#include <iostream>
#include <cmath>
#include <cstdlib>
#include <algorithm>

#include "client/panels/gamePanel.h"
#include "client/panels/button.h"
#include "client/soundmanager.h"
#include "client/uiController.h"

/* IDEAS (IGNORE):
 * - improve UI of table: slots fit to tile sprite, more distance between rows and so on
 * - also resize rows not just cols, we can fit more with more rows than with more cols
 * - add area for rack, can move tiles between rack and table
 * - create tile pool and generate 13 random tiles from pool onto rack (tile id -> texture)
 */
static constexpr int POS_MULT = 100000; // pos encoding

GamePanel::GamePanel(UiController& ui): Panel(ui) {
    returnButton = std::make_unique<Button>(150, 1000, 240, 100, sf::Vector2f(0, 0),"title_button.png",
        "pen-click.mp3", "Return", [&]() {
        uiController.switchToPanel("title");
    }, uiController);

    gridSize = sf::Vector2f(1200.f, 600.f);
    gridPos = sf::Vector2f( (1920.f - gridSize.x) / 2.f, (1080.f - gridSize.y) / 2.f );
    cols = 16; // if changed, manually change check in shrink space
    rows = 6;

    slotSize = 96.f;
    minSlotSize = 48.f;

    slotPadding = 8.f;
    slotWidth = slotSize;
    slotHeight = slotSize;
    tileScale = 1.f;

    spawnSlot = sf::Vector2f(gridPos.x - 150.f, gridPos.y + 20.f);

    computeDimensions();
}

GamePanel::~GamePanel() = default;


void GamePanel::on_enter() {
    std::cout << "Entering Game" << std::endl;
    uiController.soundManager.play(uiController.soundManager.getIdFromFilename("woosh.mp3"));
}

void GamePanel::on_exit() {
    std::cout << "Exiting GamePanel" << std::endl;
}

void GamePanel::tick() {
    returnButton->tick();

    computeDimensions();
}


void GamePanel::computeDimensions() {
    slotWidth = gridSize.x / static_cast<float>(cols);
    slotHeight = gridSize.y / static_cast<float>(rows);

    slotWidth = std::max(slotWidth, minSlotSize);
    slotHeight = std::max(slotHeight, minSlotSize);

    const sf::Texture* texture = uiController.imageManager.getTexture(
        uiController.imageManager.getIdFromFilename("tile_joker_black.png"));

    if (!texture) return;

    float texWidth = static_cast<float>(texture->getSize().x);
    float texHeight = static_cast<float>(texture->getSize().y);

    // square slots if texture no size
    if (texWidth <= 0.f || texHeight <= 0.f) return;

    float innerWidth = std::max(1.f, slotWidth  - slotPadding);
    float innerHeight = std::max(1.f, slotHeight - slotPadding);

    float scaleW = innerWidth / texWidth;
    float scaleH = innerHeight / texHeight;

    tileScale = std::min(scaleW, scaleH);

    if (tileScale <= 0.f) tileScale = 1.f;
}


// draw helpers
sf::Vector2i GamePanel::getSlot(const sf::Vector2f& p) const {
    sf::Vector2f localPos = p - gridPos;

    int col = static_cast<int>(std::floor(localPos.x / slotWidth));
    int row = static_cast<int>(std::floor(localPos.y / slotHeight));

    return {row, col};
}

sf::FloatRect GamePanel::slotBounds(int row, int col) const {
    return {{gridPos.x + static_cast<float>(col) * slotWidth, gridPos.y + static_cast<float>(row) * slotHeight}, {slotWidth, slotHeight}};
}

float GamePanel::adjustTileScale(const sf::Texture* texture) const {
    if (!texture) return tileScale;

    float texWidth = static_cast<float>(texture->getSize().x);
    float texHeight = static_cast<float>(texture->getSize().y);

    if (texWidth <= 0.f || texHeight <= 0.f) return tileScale;

    float targetWidth = std::max(1.f, slotWidth - slotPadding);
    float targetHeight = std::max(1.f, slotHeight - slotPadding);

    float newX = targetWidth / texWidth;
    float newY = targetHeight / texHeight;

    return std::min(newX, newY);
}

void GamePanel::drawBackground(sf::RenderWindow& window) {
    if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("title_background.png"))) {
        sf::Sprite sprite(*texture);

        sf::Vector2f targetSize(1920, 1080);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setScale(sf::Vector2f(targetSize.x / bounds.size.x, targetSize.y / bounds.size.y));

        window.draw(sprite);
    }
}

void GamePanel::drawGrid(sf::RenderWindow& window) {
    sf::Vector2f renderGridSize(static_cast<float>(cols) * slotWidth, static_cast<float>(rows) * slotHeight);

    sf::RectangleShape bgGrid(renderGridSize);
    bgGrid.setPosition(gridPos);
    bgGrid.setFillColor(sf::Color(255, 255, 255, 10));
    window.draw(bgGrid);

    float innerOff = slotPadding * 0.5f;
    float innerWidth = std::max(1.f, slotWidth - slotPadding);
    float innerHeight = std::max(1.f, slotHeight - slotPadding);

    // draw slots
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            sf::FloatRect sb = slotBounds(r, c);

            sf::RectangleShape slotSquare({innerWidth, innerHeight});
            slotSquare.setPosition({sb.position.x + innerOff, sb.position.y + innerOff});
            slotSquare.setFillColor(sf::Color(255, 255, 255, 30));
            window.draw(slotSquare);
        }
    }
}

void GamePanel::drawTable(sf::RenderWindow& window) {
    const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"));

    for (const auto &ts : tableSets) {
        // encode position
        int rowTs = ts.position / POS_MULT;
        int colTs = ts.position % POS_MULT;

        for (size_t i = 0; i < ts.tiles.size(); i++) {
            if (!texture) continue;

            sf::Sprite tileSprite(*texture);
            float currScale = adjustTileScale(texture);
            tileSprite.setScale({currScale, currScale});

            sf::FloatRect spriteGb = tileSprite.getGlobalBounds();

            sf::FloatRect sb = slotBounds(rowTs, colTs + static_cast<int>(i));

            float px = sb.position.x + (sb.size.x - spriteGb.size.x) / 2.f;
            float py = sb.position.y + (sb.size.y - spriteGb.size.y) / 2.f;
            tileSprite.setPosition({px, py});

            window.draw(tileSprite);
        }
    }
}

void GamePanel::drawHighlight(sf::RenderWindow& window) {
    if (moving && movingSprite.has_value()) {
        sf::FloatRect spriteGb = movingSprite->getGlobalBounds();
        sf::Vector2f spriteCenterP = movingSprite->getPosition() + sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f);

        sf::Vector2f renderGridSize(static_cast<float>(cols) * slotWidth, static_cast<float>(rows) * slotHeight);
        sf::FloatRect gridSquare(gridPos, renderGridSize);

        // do not show highlights if sprite outside table
        if (!gridSquare.contains(spriteCenterP)) return;

        auto nearestSlotP = getSlot(spriteCenterP);
        int slotRow = std::clamp(nearestSlotP.x, 0, rows - 1);
        int slotCol = std::clamp(nearestSlotP.y, 0, cols - 1);

        // draw center highlight
        sf::FloatRect centerSlot = slotBounds(slotRow, slotCol);

        float innerOff = slotPadding * 0.5f;
        float innerWidth = std::max(1.f, slotWidth - slotPadding);
        float innerHeight = std::max(1.f, slotHeight - slotPadding);

        sf::RectangleShape centerSlotSquare({innerWidth, innerHeight});
        centerSlotSquare.setPosition({centerSlot.position.x + innerOff, centerSlot.position.y + innerOff});
        centerSlotSquare.setFillColor(sf::Color(255, 255, 255, 200));
        window.draw(centerSlotSquare);

        const int rOffset[4] = {-1, 1, 0, 0};
        const int cOffset[4] = {0, 0, -1, 1};

        // draw offset highlights
        for (int i = 0; i < 4; i++) {
            int currRow = slotRow + rOffset[i];
            int currCol = slotCol + cOffset[i];

            if (currRow >= 0 && currRow < rows && currCol >= 0 && currCol < cols) {
                sf::FloatRect currSlot = slotBounds(currRow, currCol);

                sf::RectangleShape slotSquare({innerWidth, innerHeight});
                slotSquare.setPosition({currSlot.position.x + innerOff, currSlot.position.y + innerOff});
                slotSquare.setFillColor(sf::Color(255, 255, 255, 90));
                window.draw(slotSquare);
            }
        }
    }
}

void GamePanel::draw(sf::RenderWindow& window) {
    window.clear(sf::Color::Black);

    drawBackground(window);

    returnButton->draw(window);

    drawGrid(window);

    drawHighlight(window);

    drawTable(window);

    // draw moving tile
    if (moving && movingSprite.has_value()) {
        window.draw(*movingSprite);
    }
}

std::vector<GamePanel::RowTs> GamePanel::buildRowTs(int row) const {
    std::vector<RowTs> rowSets;
    rowSets.reserve(tableSets.size());

    for (const auto &ts : tableSets) {
        int rowTs = ts.position / POS_MULT;
        if (rowTs != row) continue;

        RowTs t;
        t.id = ts.id;
        t.tiles = ts.tiles;
        t.startCol = ts.position % POS_MULT;
        t.row = rowTs;

        rowSets.push_back(std::move(t));
    }

    std::sort(rowSets.begin(), rowSets.end(), [](const RowTs &a, const RowTs &b){
        return a.startCol < b.startCol;
    });

    return rowSets;
}

void GamePanel::rebuildTable(int row, const std::vector<RowTs>& rowSets) {
    std::vector<rummikub::common::TableSet> restTable;
    restTable.reserve(tableSets.size());

    for (const auto &ts : tableSets) {
        int r = ts.position / POS_MULT;
        if (r != row) restTable.push_back(ts);
    }

    for (const auto &t : rowSets) {
        rummikub::common::TableSet ts;

        ts.id = t.id;
        ts.tiles = t.tiles;
        ts.position = t.row * POS_MULT + t.startCol;
        ts.type = rummikub::common::TableSetType::GROUP;
        restTable.push_back(ts);
    }

    tableSets.swap(restTable);
}

static void sortTableSets(std::vector<rummikub::common::TableSet> &sets) {
    std::sort(sets.begin(), sets.end(), [](const rummikub::common::TableSet &a, const rummikub::common::TableSet &b) {
        return a.position < b.position;
    });
}

int GamePanel::findTileSet(const std::vector<RowTs>& rowSets, int col) const {
    for (size_t i = 0; i < rowSets.size(); i++) {
        int s = rowSets[i].startCol;
        int e = s + static_cast<int>(rowSets[i].tiles.size()) - 1;

        if (col >= s && col <= e) return static_cast<int>(i);
    }

    return -1;
}

int GamePanel::findLeftSet(const std::vector<RowTs>& rowSets, int col) const {
    for (int i = static_cast<int>(rowSets.size()) - 1; i >= 0; i--) {
        int s = rowSets[i].startCol;
        int e = s + static_cast<int>(rowSets[i].tiles.size()) - 1;

        if (e == col - 1) return i;
        if (e < col - 1) break;
    }

    return -1;
}

int GamePanel::findRightSet(const std::vector<RowTs>& rowSets, int col) const {
    for (int i = 0; i < rowSets.size(); i++) {
        int s = rowSets[i].startCol;

        if (s == col + 1) return i;
        if (s > col + 1) break;
    }

    return -1;
}

void GamePanel::adjustRowTs(std::vector<RowTs>& rowSets) const {
    std::sort(rowSets.begin(), rowSets.end(), [](const RowTs &a, const RowTs &b){
        return a.startCol < b.startCol;
    });

    if (!rowSets.empty()) {
        rowSets[0].startCol = std::max(0, rowSets[0].startCol);
    }

    // ensure at least one empty slot between nodes
    for (size_t i = 1; i < rowSets.size(); i++) {
        int prevEnd = rowSets[i - 1].startCol + static_cast<int>(rowSets[i - 1].tiles.size()) - 1;
        int minStart = prevEnd + 2;
        if (rowSets[i].startCol < minStart) {
            rowSets[i].startCol = minStart;
        }
    }
}

void GamePanel::removeTile(int setIdx, int indexInTs) {
    if (setIdx < 0 || setIdx >= static_cast<int>(tableSets.size())) return;
    if (indexInTs < 0 || indexInTs >= static_cast<int>(tableSets[setIdx].tiles.size())) return;

    auto currTs = tableSets[setIdx];

    std::vector<rummikub::common::Tile> leftTiles(currTs.tiles.begin(), currTs.tiles.begin() + indexInTs);
    std::vector<rummikub::common::Tile> rightTiles;

    if (indexInTs + 1 <= static_cast<int>(currTs.tiles.size()) - 1) {
        rightTiles.assign(currTs.tiles.begin() + indexInTs + 1, currTs.tiles.end());
    }

    int rowTs = currTs.position / POS_MULT;
    int colTs = currTs.position % POS_MULT;

    // split left
    if (!leftTiles.empty()) {
        tableSets[setIdx].tiles = std::move(leftTiles);
    } else {
        tableSets.erase(tableSets.begin() + setIdx);
    }

    // split right
    if (!rightTiles.empty()) {
        rummikub::common::TableSet rightTs;

        rightTs.id = currTs.id + "_r";
        rightTs.tiles = std::move(rightTiles);
        rightTs.position = rowTs * POS_MULT + (colTs + indexInTs + 1);
        rightTs.type = currTs.type;

        int insertP = std::min(setIdx + 1, static_cast<int>(tableSets.size()));
        tableSets.insert(tableSets.begin() + insertP, rightTs);
    }

    sortTableSets(tableSets);
}

void GamePanel::placeTile(int row, int col, const rummikub::common::Tile& tile) {
    if (row < 0 || row >= rows) return;
    if (col < 0) col = 0;

    ensureSpace(col + 3);

    // build table sets that belong to this row
    std::vector<RowTs> rowSets = buildRowTs(row);
    int localTsIdx = findTileSet(rowSets, col);


    // scenario 1: slot is empty
    if (localTsIdx < 0) {
        int leftIdx = findLeftSet(rowSets, col);
        int rightIdx = findRightSet(rowSets, col);

        // no neighbors
        if (leftIdx < 0 && rightIdx < 0) {
            RowTs newTs;
            newTs.id = "set_" + tile.id;
            newTs.tiles = {tile};
            newTs.startCol = col;
            newTs.row = row;
            rowSets.push_back(std::move(newTs));
        }
        // left neighbor
        else if (leftIdx >= 0 && rightIdx < 0) {
            rowSets[leftIdx].tiles.push_back(tile);
        }
        // right neighbor
        else if (leftIdx < 0 && rightIdx >= 0) {
            rowSets[rightIdx].tiles.insert(rowSets[rightIdx].tiles.begin(), tile);
            rowSets[rightIdx].startCol = col;
        }
        // both neighbors, move them away
        else {
            rowSets[leftIdx].startCol = std::max(0, rowSets[leftIdx].startCol - 1);
            rowSets[rightIdx].startCol = rowSets[rightIdx].startCol + 1;

            RowTs newTs;
            newTs.id = "set_" + tile.id;
            newTs.tiles = {tile};
            newTs.startCol = col;
            newTs.row = row;
            rowSets.push_back(std::move(newTs));
        }

        adjustRowTs(rowSets);
        rebuildTable(row, rowSets);
        ensureSpace(col + 1);
        shrinkSpace();
        sortTableSets(tableSets);
        return;
    }

    // scenario 2: slot is occupied, split between left, middle and right table set
    RowTs currTs = rowSets[localTsIdx];

    int localTileIdx = col - currTs.startCol;
    localTileIdx = std::clamp(localTileIdx, 0, static_cast<int>(currTs.tiles.size()) - 1);

    std::vector<rummikub::common::Tile> leftTiles;
    if (localTileIdx > 0) leftTiles.assign(currTs.tiles.begin(), currTs.tiles.begin() + localTileIdx);

    std::vector<rummikub::common::Tile> rightTiles;
    rightTiles.assign(currTs.tiles.begin() + localTileIdx, currTs.tiles.end());

    std::vector<RowTs> newRowSets;
    newRowSets.reserve(rowSets.size());
    for (size_t i = 0; i < rowSets.size(); i++) {
        if (static_cast<int>(i) == localTsIdx) continue; // skip current table set
        newRowSets.push_back(rowSets[i]);
    }

    if (!leftTiles.empty()) {
        RowTs leftTs;
        leftTs.id = currTs.id + "_l";
        leftTs.tiles = leftTiles;
        leftTs.startCol = std::max(0, currTs.startCol - 1);
        leftTs.row = row;
        newRowSets.push_back(std::move(leftTs));
    }

    RowTs midTs;
    midTs.id = "set_" + tile.id;
    midTs.tiles = {tile};
    midTs.startCol = col;
    midTs.row = row;
    newRowSets.push_back(std::move(midTs));

    if (!rightTiles.empty()) {
        RowTs rightTs;
        rightTs.id = currTs.id + "_r";
        rightTs.tiles = rightTiles;
        rightTs.startCol = col + 2;
        rightTs.row = row;
        newRowSets.push_back(std::move(rightTs));
    }

    adjustRowTs(newRowSets);
    rebuildTable(row, newRowSets);
    ensureSpace(col + 1);
    shrinkSpace();
    sortTableSets(tableSets);
}

void GamePanel::ensureSpace(int col) {
    if (col < 0) return;

    if (col < cols) return;

    int newCols = col + 1;

    float candidateWidth = gridSize.x / static_cast<float>(newCols);

    if (candidateWidth >= minSlotSize) {
        cols = newCols;
        slotWidth  = candidateWidth;
        slotHeight = gridSize.y / static_cast<float>(rows);

        if (const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
            tileScale = adjustTileScale(tex);
        }
    } else {
        cols = newCols;
        slotWidth = minSlotSize;
        slotHeight = std::max(minSlotSize, gridSize.y / static_cast<float>(rows));

        if (const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
            tileScale = adjustTileScale(tex);
        }
    }
}

void GamePanel::shrinkSpace() {
    int maxUsed = -1;

    for (const auto &ts: tableSets) {
        int colTs = ts.position % POS_MULT;
        maxUsed = std::max(maxUsed, colTs + static_cast<int>(ts.tiles.size()));
    }


    if (maxUsed < cols - 3 && cols > 16) {
        cols = std::max(16, maxUsed + 3);

        slotWidth  = gridSize.x / static_cast<float>(cols);
        slotHeight = gridSize.y / static_cast<float>(rows);

        slotWidth  = std::max(slotWidth, minSlotSize);
        slotHeight = std::max(slotHeight, minSlotSize);


        if (const sf::Texture* tex = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
            tileScale = adjustTileScale(tex);
        }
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

                movingFromTable = false;
                movingPrevRow = -1;
                movingPrevCol = -1;

                // spawn tile at spawn slot
                if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
                    float scale = adjustTileScale(texture);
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
                    int rowTs = currTs.position / POS_MULT;
                    int colTs = currTs.position % POS_MULT;

                    for (size_t j = 0; j < currTs.tiles.size(); j++) {
                        sf::FloatRect currSlot = slotBounds(rowTs, colTs + static_cast<int>(j));
                        if (currSlot.contains(mousePos)) {
                            // pick up tile, remove from set and move
                            rummikub::common::Tile t = currTs.tiles[j];

                            movingFromTable = true;
                            movingPrevRow = rowTs;
                            movingPrevCol = colTs + static_cast<int>(j);

                            removeTile(static_cast<int>(i), static_cast<int>(j));

                            moving = true;

                            movingTile = t;

                            if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("tile_joker_black.png"))) {
                                float scale = adjustTileScale(texture);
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

                // if inside grid, snap to nearest slot
                sf::Vector2f renderGridSize(static_cast<float>(cols) * slotWidth, static_cast<float>(rows) * slotHeight);
                sf::FloatRect gridSquare(gridPos, renderGridSize);

                sf::FloatRect spriteGb = movingSprite->getGlobalBounds();
                sf::Vector2f spriteCenter = movingSprite->getPosition() + sf::Vector2f(spriteGb.size.x / 2.f, spriteGb.size.y / 2.f);

                if (gridSquare.contains(spriteCenter)) {
                    auto nearestSlot = getSlot(spriteCenter);
                    int row = std::clamp(nearestSlot.x, 0, rows - 1);
                    int col = std::max(0, nearestSlot.y);

                    placeTile(row, col, movingTile);
                } else {
                    if (movingFromTable && movingPrevRow >= 0 && movingPrevCol >= 0) {
                        placeTile(movingPrevRow, movingPrevCol, movingTile);
                    }
                }

                moving = false;
                movingSprite.reset();
            }
        }
    }

    returnButton->handle_event(event, window);
}