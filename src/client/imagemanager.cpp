#include "imagemanager.h"

#include <algorithm>
#include <cctype>
#include <iostream>

static std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); });
    return s;
}

ImageManager::ImageManager() {}

bool ImageManager::init(const std::filesystem::path& assetsDir) {
    std::vector<std::filesystem::path> imagesDir = {assetsDir / "images", assetsDir / "tiles"};

    const std::vector<std::string> exts = {".png", ".jpg", ".jpeg", ".bmp", ".tga", ".gif"};

    for (const auto& dir : imagesDir) {
        if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir)) {
            std::cerr << "ImageManager: images directory not found: " << dir << std::endl;
            return false;
        }

        for (auto &p : std::filesystem::recursive_directory_iterator(dir)) {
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

            sf::Texture tex;
            if (!tex.loadFromFile(path.string())) {
                std::cerr << "ImageManager: failed to load texture: " << path << std::endl;
                continue;
            }
            tex.setSmooth(true);
            (void)tex.generateMipmap();

            int id = static_cast<int>(textures.size());
            textures.push_back(std::move(tex));
            names.push_back(basename);
            nameToId[basename_l] = id;
            std::cout << "ImageManager: loaded texture " << path << " as id=" << id << std::endl;
        }
    }

    return !textures.empty();
}

int ImageManager::getIdFromFilename(const std::string& filename) const {
    auto key = to_lower(filename);
    auto it = nameToId.find(key);
    if (it != nameToId.end()) return it->second;
    std::cerr << "ImageManager: filename not found: " << filename << std::endl;
    return -1;
}

const sf::Texture* ImageManager::getTexture(int id) const {
    if (id < 0 || static_cast<size_t>(id) >= textures.size()){
        std::cerr << "ImageManager: invalid texture id=" << id << std::endl;
        return nullptr;
    }
    return &textures[id];
}
