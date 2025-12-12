#include "imagemanager.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <future>
#include <vector>
#include <SFML/Graphics.hpp>
#include <chrono>

/**
* @file imagemanager.cpp
* @brief Implementation of the ImageManager class responsible for loading and managing images.
*/

/**
* @brief Converts a string to lowercase
* @param s The input string
* @return The lowercase version of the string
*/
static std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); });
    return s;
}

/// @brief Constructs an ImageManager object
ImageManager::ImageManager() {}

/**
* @brief Initializes the ImageManager by loading images from the specified assets directory
* @param assetsDir The path to the assets directory
* @return True if initialization was successful, false otherwise
*/
bool ImageManager::init(const std::filesystem::path& assetsDir) {
    auto start_init = std::chrono::high_resolution_clock::now();


    std::vector<std::filesystem::path> imagesDir = {assetsDir / "images", assetsDir / "tiles"};

    const std::vector<std::string> exts = {".png", ".jpg", ".jpeg", ".bmp", ".tga", ".gif"};

    //gather paths of files
    std::vector<std::filesystem::path> files;
    for (const auto& dir : imagesDir) {//collect files
        if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir)) {
            std::cerr << "ImageManager: images directory not found: " << dir << std::endl;
            return false;
        }

        for (auto &p : std::filesystem::recursive_directory_iterator(dir)) {
            if (!p.is_regular_file()) continue;
            auto path = p.path();
            auto ext = to_lower(path.extension().string());
            if (std::find(exts.begin(), exts.end(), ext) == exts.end()) continue;
            files.push_back(p.path());
        }
    }

    // Load files concurrently
    std::vector<std::future<std::pair<std::string, sf::Image>>> futures;
    for (auto &path : files) {
        futures.push_back(std::async(std::launch::async, [path] {
            sf::Image img;
            if (!img.loadFromFile(path.string())) return std::make_pair(std::string(), sf::Image{});
            return std::make_pair(path.filename().string(), std::move(img));
        }));
    }

    std::cout << "ImageManager: loading " << futures.size() << " images..." << std::endl;

    // Collect results
    for (auto &fut : futures) {
        auto [basename, img] = fut.get();
        if (basename.empty()) continue;

        std::string basename_l = to_lower(basename);
        if (nameToId.find(basename_l) != nameToId.end()) {
            std::cerr << "ImageManager: duplicate basename, skipping: " << basename << std::endl;
            continue;
        }

        sf::Texture tex;
        if (!tex.loadFromImage(img)) continue;
        tex.setSmooth(true);
        (void)tex.generateMipmap();

        int id = static_cast<int>(textures.size());
        textures.push_back(std::move(tex));
        names.push_back(basename);
        nameToId[basename_l] = id;
        std::cout << "ImageManager: loaded texture " << basename << " as id=" << id << std::endl;
    }
    std::cout << "ImageManager: loaded " << textures.size() << " images." << std::endl;

    auto end_init = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_init - start_init;
    std::cout << "ImageManager: initialization took " << elapsed.count() << " seconds." << std::endl;

    return !textures.empty();
}

// bool ImageManager::init(const std::filesystem::path& assetsDir) {
//     std::vector<std::filesystem::path> imagesDir = {assetsDir / "images", assetsDir / "tiles"};

//     const std::vector<std::string> exts = {".png", ".jpg", ".jpeg", ".bmp", ".tga", ".gif"};

//     for (const auto& dir : imagesDir) {
//         if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir)) {
//             std::cerr << "ImageManager: images directory not found: " << dir << std::endl;
//             return false;
//         }

//         for (auto &p : std::filesystem::recursive_directory_iterator(dir)) {
//             if (!p.is_regular_file()) continue;
//             auto path = p.path();
//             auto ext = to_lower(path.extension().string());
//             if (std::find(exts.begin(), exts.end(), ext) == exts.end()) continue;

//             std::string basename = path.filename().string();
//             std::string basename_l = to_lower(basename);
//             if (nameToId.find(basename_l) != nameToId.end()) {
//                 std::cerr << "ImageManager: duplicate basename, skipping: " << basename << std::endl;
//                 continue;
//             }

//             sf::Texture tex;
//             if (!tex.loadFromFile(path.string())) {
//                 std::cerr << "ImageManager: failed to load texture: " << path << std::endl;
//                 continue;
//             }
//             tex.setSmooth(true);
//             (void)tex.generateMipmap();

//             int id = static_cast<int>(textures.size());
//             textures.push_back(std::move(tex));
//             names.push_back(basename);
//             nameToId[basename_l] = id;
//             std::cout << "ImageManager: loaded texture " << path << " as id=" << id << std::endl;
//         }
//     }

//     return !textures.empty();
// }

/**
* @brief Gets the ID of an image from its filename
* @param filename The filename of the image
* @return The ID of the image, or -1 if not found
*/
int ImageManager::getIdFromFilename(const std::string& filename) const {
    auto key = to_lower(filename);
    auto it = nameToId.find(key);
    if (it != nameToId.end()) return it->second;
    std::cerr << "ImageManager: filename not found: " << filename << std::endl;
    return -1;
}

/**
* @brief Gets the texture for a given image ID
* @param id The ID of the image
* @return A pointer to the texture, or nullptr if not found
*/
const sf::Texture* ImageManager::getTexture(int id) const {
    if (id < 0 || static_cast<size_t>(id) >= textures.size()){
        std::cerr << "ImageManager: invalid texture id=" << id << std::endl;
        return nullptr;
    }
    return &textures[id];
}
