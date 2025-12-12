#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

/**
* @file imagemanager.h
* @brief Header file for the ImageManager class
*/

/**
* @class ImageManager
* @brief Manages loading and retrieval of images/textures
*/
class ImageManager {
public:
    /// @brief Constructs an ImageManager object
    ImageManager();

    // Scan assetsDir / "images" and load textures.
    /**
    * @brief Initializes the ImageManager by loading images from the specified assets directory
    * @param assetsDir The path to the assets directory
    * @return True if initialization was successful, false otherwise
    */
    bool init(const std::filesystem::path& assetsDir);

    // Return id for a given filename (basename). Returns -1 if not found.
    /**
    * @brief Gets the ID of an image from its filename
    * @param filename The filename of the image
    * @return The ID of the image, or -1 if not found
    */
    int getIdFromFilename(const std::string& filename) const;

    // Get pointer to texture by id (or nullptr)
    /**
    * @brief Gets the texture for a given image ID
    * @param id The ID of the image
    * @return A pointer to the texture, or nullptr if not found
    */
    const sf::Texture* getTexture(int id) const;

private:
    std::vector<sf::Texture> textures;
    std::vector<std::string> names; // basename per id
    std::unordered_map<std::string,int> nameToId;
};
