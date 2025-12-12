#include "fontmanager.h"

#include <SFML/Graphics/Font.hpp>
#include <algorithm>
#include <cctype>
#include <iostream>

/**
* @file fontmanager.cpp
* @brief Implementation of the FontManager class responsible for loading and managing fonts.
*/

/**
* @brief Converts a string to lowercase
* @param s The string to convert
* @return The lowercase version of the string
*/
static std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); });
    return s;
}

/// @brief Constructs a FontManager object
FontManager::FontManager() {}

/**
* @brief Initializes the FontManager by loading fonts from the assets directory
* @param assetsDir The path to the assets directory
* @return True if fonts were loaded successfully, false otherwise
*/
bool FontManager::init(const std::filesystem::path& assetsDir) {
    std::filesystem::path imagesDir = assetsDir / "fonts";
    if (!std::filesystem::exists(imagesDir) || !std::filesystem::is_directory(imagesDir)) {
        std::cerr << "ImageManager: images directory not found: " << imagesDir << std::endl;
        return false;
    }

        const std::vector<std::string> exts = {".ttf"};

        for (auto &p : std::filesystem::recursive_directory_iterator(imagesDir)) {
            if (!p.is_regular_file()) continue;
            auto path = p.path();
            auto ext = to_lower(path.extension().string());
            if (std::find(exts.begin(), exts.end(), ext) == exts.end()) continue;

            std::string basename = path.filename().string();
            std::string basename_l = to_lower(basename);
            if (nameToId.find(basename_l) != nameToId.end()) {
                std::cerr << "ImageManager: duplicate basename, skipping: " << basename << std::endl;
                continue;
            }
            sf::Font font;
            if(!font.openFromFile(path.string())){
                std::cerr << "FontManager: failed to load font: " << path << std::endl;
                continue;
            }

            int id = static_cast<int>(fonts.size());
            fonts.push_back(std::move(font));
            names.push_back(basename);
            nameToId[basename_l] = id;
            std::cout << "FontManager: loaded font " << path << " as id=" << id << std::endl;
        }

        return !fonts.empty();
}

/**
* @brief Gets the font ID corresponding to a given filename
* @param filename The filename of the font
* @return The font ID, or -1 if not found
*/
int FontManager::getIdFromFilename(const std::string& filename) const {
    auto key = to_lower(filename);
    auto it = nameToId.find(key);
    if (it != nameToId.end()) return it->second;
    std::cerr << "FontManager: filename not found: " << filename << std::endl;
    return -1;
}

/**
* @brief Gets the font corresponding to a given ID
* @param id The font ID
* @return Pointer to the sf::Font object, or nullptr if ID is invalid
*/
const sf::Font* FontManager::getFont(int id) const {
    if (id < 0 || static_cast<size_t>(id) >= fonts.size()){
        std::cerr << "FontManager: invalid font id=" << id << std::endl;
        return nullptr;
    }
    return &fonts[id];
}
