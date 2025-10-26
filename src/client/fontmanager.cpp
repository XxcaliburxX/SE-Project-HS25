#include "fontmanager.h"

#include <SFML/Graphics/Font.hpp>
#include <algorithm>
#include <cctype>
#include <iostream>

static std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); });
    return s;
}

FontManager::FontManager() {}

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

int FontManager::getIdFromFilename(const std::string& filename) const {
    auto key = to_lower(filename);
    auto it = nameToId.find(key);
    if (it != nameToId.end()) return it->second;
    std::cerr << "FontManager: filename not found: " << filename << std::endl;
    return -1;
}

const sf::Font* FontManager::getFont(int id) const {
    if (id < 0 || static_cast<size_t>(id) >= fonts.size()){
        std::cerr << "FontManager: invalid font id=" << id << std::endl;
        return nullptr;
    }
    return &fonts[id];
}
