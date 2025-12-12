#include "soundmanager.h"

#include <algorithm>
#include <cctype>
#include <iostream>

/**
* @file soundmanager.cpp
* @brief Implementation of the SoundManager class responsible for managing audio playback.
*/

using namespace std::literals;

/**
* @brief Converts a string to lowercase.
* @param s The string to convert.
* @return The lowercase version of the string.
*/
static std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); });
    return s;
}

/// @brief Constructor for SoundManager.
SoundManager::SoundManager() {
}

/**
* @brief Reads in audio files from the specified assets directory.
* @param assetsDir The path to the assets directory.
* @return True if audio files were successfully read in, false otherwise.
*/
bool SoundManager::init_read_in_audio_files(const std::filesystem::path& assetsDir){
    // Project layout: assets/audio/{music,sounds,...}
    std::filesystem::path audioDir = assetsDir / "audio";
    if (!std::filesystem::exists(audioDir) || !std::filesystem::is_directory(audioDir)) {
        std::cerr << "SoundManager: audio directory not found: " << audioDir << std::endl;
        return false;
    }

    // common audio extensions to not read in folders or non-audio files
    const std::vector<std::string> exts = {".ogg", ".wav", ".mp3", ".flac"};

    // First: load streamed music from audio/music
    std::filesystem::path musicDir = audioDir / "music";
    if (std::filesystem::exists(musicDir) && std::filesystem::is_directory(musicDir)) {
        for (auto &p : std::filesystem::recursive_directory_iterator(musicDir)) {
            if (!p.is_regular_file()) continue;
            auto path = p.path();
            auto ext = to_lower(path.extension().string());
            if (std::find(exts.begin(), exts.end(), ext) == exts.end()) continue;

            std::string basename = path.filename().string();
            if (nameToId.find(basename) != nameToId.end()) {
                std::cerr << "SoundManager: duplicate basename, skipping: " << basename << std::endl;
                continue;
            }

            auto m = std::make_unique<sf::Music>();
            if (!m->openFromFile(path.string())) {
                std::cerr << "SoundManager: failed to open music (streamed): " << path << std::endl;
                continue;
            }
            Entry e{Type::Music, musics.size(), basename};
            int id = static_cast<int>(entries.size());
            entries.push_back(e);
            musics.push_back(std::move(m));
            nameToId[basename] = id;
            std::cout << "SoundManager: loaded streamed music: " << path << " as id=" << id << std::endl;
        }
    }

    // Second: load buffered sounds from audio/sounds
    std::filesystem::path soundsDir = audioDir / "sounds";
    if (std::filesystem::exists(soundsDir) && std::filesystem::is_directory(soundsDir)) {
        for (auto &p : std::filesystem::recursive_directory_iterator(soundsDir)) {
            if (!p.is_regular_file()) continue;
            auto path = p.path();
            auto ext = to_lower(path.extension().string());
            if (std::find(exts.begin(), exts.end(), ext) == exts.end()) continue;

            std::string basename = path.filename().string();
            if (nameToId.find(basename) != nameToId.end()) {
                std::cerr << "SoundManager: duplicate basename, skipping: " << basename << std::endl;
                continue;
            }

            sf::SoundBuffer buf;
            if (!buf.loadFromFile(path.string())) {
                std::cerr << "SoundManager: failed to load sound buffer: " << path << std::endl;
                continue;
            }
            Entry e{Type::Buffer, buffers.size(), basename};
            int id = static_cast<int>(entries.size());
            entries.push_back(e);
            buffers.push_back(std::move(buf));
            nameToId[basename] = id;
            std::cout << "SoundManager: loaded buffer sound: " << path << " as id=" << id << std::endl;
        }
    }
    return true;
}

/**
* @brief Initializes the SoundManager with audio files from the specified assets directory.
* @param assetsDir The path to the assets directory.
* @return True if initialization was successful, false otherwise.
*/
bool SoundManager::init(const std::filesystem::path& assetsDir) {
    
    soundPool.reserve(MAX_CONCURRENT_SOUNDS);

    if (!init_read_in_audio_files(assetsDir)) {
        std::cerr << "SoundManager: failed to initialize audio files." << std::endl;
        return false;
    }

    return !entries.empty();
}

/**
* @brief Retrieves the sound ID associated with the given filename.
* @param filename The filename of the sound.
* @return The sound ID, or -1 if not found.
*/
int SoundManager::getIdFromFilename(const std::string& filename) const {
    auto it = nameToId.find(filename);
    if (it != nameToId.end()) return it->second;

    return -1;
}

//stop music (return false if ID is invalid or not music)
/**
* @brief Stops the music associated with the given sound ID.
* @param id The sound ID.
* @return True if the music was successfully stopped, false otherwise.
*/
bool SoundManager::stopMusic(int id){
    //sanity check id
    if (id < 0 || static_cast<size_t>(id) >= entries.size()) return false;

    const Entry &e = entries[id];
    if (e.type == Type::Music) {
        sf::Music *m = musics[e.index].get();
        
        m->stop();
        return true;
    } 
    return false;
}
//play sounds or music (repeat true)
/**
* @brief Plays the sound or music associated with the given sound ID.
* @param id The sound ID.
* @return True if the sound or music was successfully played, false otherwise.
*/
bool SoundManager::play(int id) {
    //sanity check id
    if (id < 0 || static_cast<size_t>(id) >= entries.size()) return false;

    const Entry &e = entries[id];
    if (e.type == Type::Music) {
        return playMusic(id, true);
    } else {
        if(!globalSoundEffectsON) return true;
        if (e.index >= buffers.size()) return false;
        // find a stopped sound in pool
        for (auto &s : soundPool) {
            if (s && s->getStatus() == sf::Sound::Status::Stopped) {
                s->setBuffer(buffers[e.index]);
                s->setVolume(globalVolume);
                s->play();
                return true;
            }
        }
        // no stopped sound found, create a new one if we have capacity
        if (soundPool.size() < MAX_CONCURRENT_SOUNDS) {
            soundPool.emplace_back(std::make_unique<sf::Sound>(buffers[e.index]));
            soundPool.back()->play();
            return true;
        }
        // no available sound slot
        std::cerr << "SoundManager: no available sound slots to play id=" << id << std::endl;
        return false;
    }
}

//stop all playing sounds and music
/// @brief Stops all currently playing sounds and music.
void SoundManager::stopAll() {
    for (auto &m : musics) if (m) m->stop();
    for (auto &s : soundPool) if (s && s->getStatus() != sf::Sound::Status::Stopped) s->stop();
}

/// @brief Stops all currently playing music.
void SoundManager::stopAllMusic(){
    for (auto &m : musics) if (m) m->stop();
}

/**
* @brief Sets the volume for the music associated with the given sound ID.
* @param id The sound ID.
* @param volume The volume level (0.0 to 100.0).
* @return True if the volume was successfully set, false otherwise.
*/
bool SoundManager::setMusicVolume(int id, float volume) {
    if (id < 0 || static_cast<size_t>(id) >= entries.size()) return false;

    const Entry &e = entries[id];

    if (e.type != Type::Music) return false;
    if (e.index >= musics.size()) return false;

    sf::Music *m = musics[e.index].get();
    if (!m) return false;

    m->setVolume(std::clamp(volume, 0.f, 100.f));
    return true;
}

// should only be called by settings panel
/**
* @brief Sets the global volume for all music.
* @param volume The volume level (0.0 to 100.0).
*/
void SoundManager::setAllMusicVolume(float volume) {
    globalVolume = std::clamp(volume, 0.f, 100.f);

    settingsVolume = volume;

    for (auto& m : musics) {
        if (m) {
            m->setVolume(globalVolume);
        }
    }

}

/**
* @brief Enables or disables global music playback.
* @param on True to enable music, false to disable.
*/
void SoundManager::setGlobalMusicON(bool on){
    stopAllMusic();
    globalMusicON = on;
}

/**
* @brief Enables or disables global sound effects playback.
* @param on True to enable sound effects, false to disable.
*/
void SoundManager::setGlobalSoundEffects(bool on){
    globalSoundEffectsON = on;
}

// playlist methods
/**
* @brief Checks if the given sound ID corresponds to music.
* @param id The sound ID.
* @return True if the sound ID corresponds to music, false otherwise.
*/
bool SoundManager::isMusic(int id) const {
    if (id < 0 || static_cast<size_t>(id) >= entries.size()) return false;
    return entries[id].type == Type::Music;
}

/**
* @brief Plays the music associated with the given sound ID.
* @param id The sound ID.
* @param loop True to loop the music, false otherwise.
* @return True if the music was successfully played, false otherwise.
*/
bool SoundManager::playMusic(int id, bool loop) {
    if (id < 0 || static_cast<size_t>(id) >= entries.size()) return false;

    const Entry& e = entries[id];
    if (e.type != Type::Music) return false;
    if (!globalMusicON) return true;
    if (e.index >= musics.size()) return false;

    sf::Music* m = musics[e.index].get();
    if (!m) return false;

    m->stop();
    m->setLooping(loop);
    m->setVolume(globalVolume);
    m->play();
    return true;
}

/**
* @brief Gets the current status of the music associated with the given sound ID.
* @param id The sound ID.
* @return The current status of the music (Playing, Paused, Stopped).
*/
sf::Music::Status SoundManager::getMusicStatus(int id) const {
    if (id < 0 || static_cast<size_t>(id) >= entries.size()) return sf::Music::Status::Stopped;

    const Entry& e = entries[id];
    if (e.type != Type::Music) return sf::Music::Status::Stopped;

    if (e.index >= musics.size()) return sf::Music::Status::Stopped;

    const auto* m = musics[e.index].get();
    if (!m) return sf::Music::Status::Stopped;

    return m->getStatus();
}