#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

class ImageManager {
public:
    ImageManager();

    // Scan assetsDir / "images" and load textures.
    bool init(const std::filesystem::path& assetsDir);

    // Return id for a given filename (basename). Returns -1 if not found.
    int getIdFromFilename(const std::string& filename) const;

    // Get pointer to texture by id (or nullptr)
    const sf::Texture* getTexture(int id) const;

private:
    std::vector<sf::Texture> textures;
    std::vector<std::string> names; // basename per id
    std::unordered_map<std::string,int> nameToId;
};
