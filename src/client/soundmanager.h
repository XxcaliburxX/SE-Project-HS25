#pragma once

#include <SFML/Audio.hpp>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#define MAX_CONCURRENT_SOUNDS 32

/**
* @file soundmanager.h
* @brief Header file for the SoundManager class
*/

/**
* @class SoundManager
* @brief Manages sound effects and music playback using SFML.
*/
class SoundManager {
public:
    /// @brief Constructor for SoundManager.
    SoundManager();
    
    /**
    * @brief Initializes the SoundManager with audio files from the specified assets directory.
    * @param assetsDir The path to the assets directory.
    * @return True if initialization was successful, false otherwise.
    */
    bool init(const std::filesystem::path& assetsDir);

    /**
    * @brief Retrieves the sound ID associated with the given filename.
    * @param filename The filename of the sound.
    * @return The sound ID, or -1 if not found.
    */
    int getIdFromFilename(const std::string& filename) const;

    /**
    * @brief Plays the sound or music associated with the given sound ID.
    * @param id The sound ID.
    * @return True if the sound or music was successfully played, false otherwise.
    */
    bool play(int id);

    /**
    * @brief Stops the sound or music associated with the given sound ID.
    * @param id The sound ID.
    * @return True if the sound or music was successfully stopped, false otherwise.
    */
    bool stopMusic(int id);

    /// @brief Stops all currently playing sounds and music.
    void stopAll();

    /// @brief Stops all currently playing music.
    void stopAllMusic();

    /**
    * @brief Sets the volume for the music associated with the given sound ID.
    * @param id The sound ID.
    * @param volume The volume level (0.0 to 100.0).
    * @return True if the volume was successfully set, false otherwise.
    */
    bool playMusic(int id, bool loop);

    /**
    * @brief Gets the current status of the music associated with the given sound ID.
    * @param id The sound ID.
    * @return The current status of the music (Playing, Paused, Stopped). 
    */    
    sf::Music::Status getMusicStatus(int id) const;

    /**
    * @brief Sets the global volume for all music.
    * @param volume The volume level (0.0 to 100.0).
    * @return True if the sound ID corresponds to music, false otherwise.
    */
    bool isMusic(int id) const;

    /**
    * @brief Sets the global volume for all music.
    * @param volume The volume level (0.0 to 100.0).
    * @return True if the volume was successfully set, false otherwise.
    */
    bool setMusicVolume(int id, float volume);

    /**
    * @brief Sets the global volume for all music.
    * @param volume The volume level (0.0 to 100.0).
    */
    void setAllMusicVolume(float volume);

    /**
    * @brief Enables or disables global music playback.
    * @param on True to enable music, false to disable.
    */
    void setGlobalMusicON(bool on);

    /**
    * @brief Enables or disables global sound effects playback.
    * @param on True to enable sound effects, false to disable.
    */
    void setGlobalSoundEffects(bool on);

    /**
    * @brief Gets the current status of global music playback.
    * @return True if global music is enabled, false otherwise.
    */
    bool getGlobalMusicOn() const {return globalMusicON;}

    float settingsVolume = 100.f;

private:
    /**
    * @enum Type
    * @brief Represents the type of sound entry (Music or Buffer).
    */
    enum class Type { Music, Buffer };

    float globalVolume = 100.f;
    bool globalMusicON = true;
    bool globalSoundEffectsON = true;

    /**
    * @struct Entry
    * @brief Represents a sound entry with its type, index, and name.
    */
    struct Entry {
        Type type;
        size_t index; // index into musics or buffers
        std::string name; // basename
    };

    std::vector<Entry> entries;

    // streamed tracks
    std::vector<std::unique_ptr<sf::Music>> musics;

    // short sounds
    std::vector<sf::SoundBuffer> buffers;

    // pool of sf::Sound (owned) for playing buffered sounds concurrently
    std::vector<std::unique_ptr<sf::Sound>> soundPool;

    // lookup by basename -> id
    std::unordered_map<std::string, int> nameToId;

    //init member function
    /**
    * @brief Initializes the SoundManager by reading audio files from the specified assets directory.
    * @param assetsDir The path to the assets directory.
    * @return True if initialization was successful, false otherwise.
    */
    bool init_read_in_audio_files(const std::filesystem::path& assetsDir);
};
