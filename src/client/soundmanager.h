#pragma once

#include <SFML/Audio.hpp>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#define MAX_CONCURRENT_SOUNDS 32

class SoundManager {
public:
    SoundManager();
    
    bool init(const std::filesystem::path& assetsDir);

    int getIdFromFilename(const std::string& filename) const;
    bool play(int id);
    bool stopMusic(int id);
    void stopAll();
    void stopAllMusic();

    bool playMusic(int id, bool loop);
    sf::Music::Status getMusicStatus(int id) const;
    bool isMusic(int id) const;

    bool setMusicVolume(int id, float volume);
    void setAllMusicVolume(float volume);

    void setGlobalMusicON(bool on);
    void setGlobalSoundEffects(bool on);

    bool getGlobalMusicOn() const {return globalMusicON;}

    float settingsVolume = 100.f;

private:
    enum class Type { Music, Buffer };

    float globalVolume = 100.f;
    bool globalMusicON = true;
    bool globalSoundEffectsON = true;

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
    bool init_read_in_audio_files(const std::filesystem::path& assetsDir);
};
