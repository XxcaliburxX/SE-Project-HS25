#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

/**
* @file fontmanager.h
* @brief Defines the FontManager class responsible for loading and managing fonts.
*/

/**
* @class FontManager
* @brief Manages loading and accessing fonts from the assets directory.
*/
class FontManager {
public:
    /// @brief Constructs an object of FontManager
    FontManager();

    // Scan assetsDir / "fonts" and load fonts.
    /**
    * @brief Initializes the FontManager by loading fonts from the assets directory
    * @param assetsDir The path to the assets directory
    * @return True if fonts were loaded successfully, false otherwise
    */
    bool init(const std::filesystem::path& assetsDir);

    // Return id for a given filename (basename). Returns -1 if not found.
    /**
    * @brief Gets the font ID corresponding to a given filename
    * @param filename The filename of the font
    * @return The font ID, or -1 if not found
    */
    int getIdFromFilename(const std::string& filename) const;

    // Get pointer to font by id (or nullptr)
    /// @brief Gets the font corresponding to a given ID
    /// @param id The font ID
    /// @return Pointer to the sf::Font object, or nullptr if ID is invalid
    const sf::Font* getFont(int id) const;

private:
    std::vector<sf::Font> fonts;
    std::vector<std::string> names; // basename per id
    std::unordered_map<std::string,int> nameToId;
};
