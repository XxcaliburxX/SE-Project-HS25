#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

class FontManager {
public:
    FontManager();

    // Scan assetsDir / "fonts" and load fonts.
    bool init(const std::filesystem::path& assetsDir);

    // Return id for a given filename (basename). Returns -1 if not found.
    int getIdFromFilename(const std::string& filename) const;

    // Get pointer to font by id (or nullptr)
    const sf::Font* getFont(int id) const;

private:
    std::vector<sf::Font> fonts;
    std::vector<std::string> names; // basename per id
    std::unordered_map<std::string,int> nameToId;
};
