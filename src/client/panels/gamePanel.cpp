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
            if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("joker_tile.png"))) {
                sf::Sprite tileSprite(*texture);

                tileSprite.setScale({0.1f, 0.1f});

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
        if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("joker_tile.png"))) {
            sf::Sprite spawnSprite(*texture);

            float textureX = static_cast<float>(texture->getSize().x);
            float textureY = static_cast<float>(texture->getSize().y);

            // set origin to middle of texture
            spawnSprite.setOrigin({textureX / 2.f, textureY / 2.f});

            spawnSprite.setScale({0.1f, 0.1f});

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

int GamePanel::getTableSetIndexAt(int row, int col, int &outIndexInSet) const {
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

void GamePanel::removeTileFromSet(int setIdx, int indexInSet) {
    if (setIdx < 0 || setIdx >= static_cast<int>(tableSets.size())) return;
    if (indexInSet < 0 || indexInSet >= static_cast<int>(tableSets[setIdx].tiles.size())) return;

    auto currTs = tableSets[setIdx];

    rummikub::common::Tile removedTile = currTs.tiles[indexInSet];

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
}



void GamePanel::placeTileAt(int row, int col, const rummikub::common::Tile& tile) {
    if (row < 0 || row >= rows) return;
    if (col < 0) col = 0;

    ensureSpace(col + 3); // ensure enough space for worst case split and shift scenario

    int indexInSet = -1;
    int idxTs = getTableSetIndexAt(row, col, indexInSet);

    // first scenario: slot is free
    if (idxTs < 0) {
        int leftIdx = -1;
        int leftTs = getTableSetIndexAt(row, col - 1, leftIdx);

        int rightIdx = -1;
        int rightTs = getTableSetIndexAt(row, col + 1, rightIdx);

        // 1) no neighbors, simply place tile as new table set
        if (leftTs < 0 && rightTs < 0) {
            rummikub::common::TableSet newTs;
            newTs.id = "set_" + tile.id;
            newTs.tiles = {tile};
            newTs.position = row * 100000 + col;
            newTs.type = rummikub::common::TableSetType::GROUP;
            tableSets.push_back(newTs);
        }

        // 2) there is a left neighbor
        else if (leftTs >= 0 && rightTs < 0) {
            tableSets[leftTs].tiles.push_back(tile);
        }

        // 3) there is a right neighbour
        else if (leftTs < 0 && rightTs >= 0) {
            tableSets[rightTs].tiles.insert(tableSets[rightTs].tiles.begin(), tile);

            // adjust new table set position
            int rowTs = tableSets[rightTs].position / 100000;
            tableSets[rightTs].position = rowTs * 100000 + col;
        }

        // 4) there are both left and right neighbors
        else {
            int leftRow = tableSets[leftTs].position / 100000;
            int rightRow = tableSets[rightTs].position / 100000;

            int leftCol = tableSets[leftTs].position % 100000;
            int rightCol = tableSets[rightTs].position % 100000;

            // move neighbors away
            int newLeftCol = std::max(0, leftCol - 1);
            tableSets[leftTs].position = leftRow * 100000 + newLeftCol;

            int newRightCol = rightCol + 1;
            tableSets[rightTs].position = rightRow * 100000 + newRightCol;

            rummikub::common::TableSet newTs;
            newTs.id = "set_" + tile.id;
            newTs.tiles = {tile};
            newTs.position = row * 100000 + col;
            newTs.type = rummikub::common::TableSetType::GROUP;
            tableSets.push_back(newTs);
        }

        ensureSpace(col + 1);
        shrinkSpace();
        return;
    }


    // second scenario: slot is occupied
    if (idxTs >= 0) {
        if (indexInSet < 0) indexInSet = 0;

        if (indexInSet >= static_cast<int>(tableSets.size())) {
            indexInSet = static_cast<int>(tableSets.size()) - 1;
        }

        auto currTs = tableSets[idxTs];
        int rowTs = currTs.position / 100000;
        int colTs = currTs.position % 100000;

        int n = static_cast<int>(currTs.tiles.size());

        std::vector<rummikub::common::Tile> leftTiles;
        if (indexInSet > 0) leftTiles = std::vector<rummikub::common::Tile>(currTs.tiles.begin(), currTs.tiles.begin() + indexInSet);

        std::vector<rummikub::common::Tile> rightTiles;
        if (indexInSet > 0) rightTiles = std::vector<rummikub::common::Tile>(currTs.tiles.begin() + indexInSet, currTs.tiles.end());

        int newLeftCol = std::max(0, colTs - 1);
        int newRightCol = colTs + indexInSet + 2;

        // split current table set and create 3 new ones
        tableSets.erase(tableSets.begin() + idxTs);

        int insertP = std::min(idxTs, static_cast<int>(tableSets.size()));

        if (!leftTiles.empty()) {
            rummikub::common::TableSet leftTs;
            leftTs.id = currTs.id + "_l";
            leftTs.tiles = leftTiles;
            leftTs.position = rowTs * 100000 + newLeftCol;
            leftTs.type = currTs.type;

            tableSets.insert(tableSets.begin() + insertP, leftTs);
            insertP++;
        }

        rummikub::common::TableSet midTs;
        midTs.id = "set_" + tile.id;
        midTs.tiles = {tile};
        midTs.position = row * 100000 + col;
        midTs.type = rummikub::common::TableSetType::GROUP;

        tableSets.insert(tableSets.begin() + insertP, midTs);
        insertP++;

        if (!rightTiles.empty()) {
            rummikub::common::TableSet rightTs;
            rightTs.id = currTs.id + "_r";
            rightTs.tiles = rightTiles;
            rightTs.position = rowTs * 100000 + newRightCol;
            rightTs.type = currTs.type;

            tableSets.insert(tableSets.begin() + insertP, rightTs);
        }

        ensureSpace(newRightCol + static_cast<int>(rightTiles.size()) + 1);
        shrinkSpace();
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
                if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("joker_tile.png"))) {
                    movingSprite.emplace(*texture);
                    movingSprite->setScale({0.1f, 0.1f});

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

                            removeTileFromSet(static_cast<int>(i), static_cast<int>(j));

                            moving = true;

                            movingTile = t;

                            if (const sf::Texture* texture = uiController.imageManager.getTexture(uiController.imageManager.getIdFromFilename("joker_tile.png"))) {
                                movingSprite.emplace(*texture);
                                movingSprite->setScale({0.1f, 0.1f});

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

                    placeTileAt(row, col, movingTile);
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