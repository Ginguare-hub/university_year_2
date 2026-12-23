module;

#include <fstream>

#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>

#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

#include "portable-file-dialogs.h"

export module Composition;

import std;
namespace fs = std::filesystem;

std::random_device rd;
std::mt19937 RNG(rd());

export class Composition;

export bool isFileExtCorrect(fs::path filepath);
export bool within(int x, int minInc, int maxExc);

export class Playlist 
{
public:
    Composition * parent;
    std::string filename;                   // Хранит название файла и его расширение (обычно .txt)
    std::vector<fs::path> tracks;
    int selection{ -1 };

    Playlist(Composition * parent, std::string filename);

    bool hasValidTrack();
    fs::path & currentTrack();
    void shuffle();
    void saveToFile();
private:
};



export class Composition 
{
public:
    std::vector<Playlist> playlists;
    fs::path dir;
    int selection{ -1 };
    sf::Music music;

    bool shouldAutoPlay = false;
    bool isMusicLoaded = false;
    bool isMusicPlaying = false;
    bool shouldShuffle = false;


    Composition(std::string dir = "playlists");

    Playlist & operator[](std::size_t index);
    const Playlist & operator[](std::size_t index) const;

    bool unloadMusic();
    bool loadMusic();
    bool playMusic();
    bool pauseMusic();
    bool stopMusic();

    bool hasValidPlaylist();
    bool hasValidTrack();
    Playlist & currentPlaylist();
    fs::path & currentTrack();

    void selectPlaylist(int);
    void selectTrack(int);
    void autoPlayNext();

    bool swapTrackUp();
    bool swapTrackDown();
    bool removeCurrentTrack();
    bool removeCurrentPlaylist();
};

Playlist::Playlist(Composition * parent, std::string filename) :
    parent{ parent },
    filename{ filename }
{
    std::ifstream file(parent->dir / filename);
    if (!file.is_open())
        throw "File failed to load!";

    std::string line;
    while(std::getline(file, line)) 
    {
        if(isFileExtCorrect(line))
            tracks.push_back(line);
    }
    //auto last = std::unique(tracks.begin(), tracks.end());
    //tracks.erase(last, tracks.end());
}

bool Playlist::hasValidTrack() 
{
    return within(selection, 0, static_cast<int>(tracks.size()));
}
fs::path & Playlist::currentTrack() 
{
    return tracks[selection];
}
void Playlist::shuffle() 
{
    std::shuffle(tracks.begin(), tracks.end(), RNG);
}

void Playlist::saveToFile()
{
    std::ofstream file(parent->dir / filename);
    if (!file.is_open())
        throw "File failed to load!";
    for (const auto & entry : tracks)
        file << entry.string() << std::endl;
}

Composition::Composition(std::string dir):
    dir{dir}
{
    music.setVolume(50.f);
    if (!fs::is_directory(dir))
        fs::create_directories(dir);

    for(const auto& entry : fs::directory_iterator(dir)) 
    {
        if(entry.is_regular_file()) 
        {
            playlists.emplace_back(this, entry.path().filename().string());
        }
    }
}


Playlist & Composition::operator[](std::size_t index) 
{
    return playlists[index];
}
const Playlist & Composition::operator[](std::size_t index) const 
{
    return playlists[index];
}

bool Composition::unloadMusic() 
{
    music.stop();
    isMusicPlaying = false;
    isMusicLoaded = false;
    return true;
}
bool Composition::loadMusic() 
{
    if(!hasValidTrack())
        return false;
    if(music.openFromFile(currentTrack())) 
    {
        isMusicLoaded = true;
        return true;
    }
    return false;
}
bool Composition::playMusic() 
{
    bool isAccepted{ false };

    if (isMusicLoaded)
    {
        isMusicPlaying = true;
        music.play();
        isAccepted = true;
    }

    return isAccepted;
}
bool Composition::pauseMusic() 
{
    bool isAccepted{ false };

    if (isMusicLoaded)
    {
        isMusicPlaying = false;
        music.pause();
        isAccepted = true;
    }

    return isAccepted;
}

bool Composition::stopMusic() 
{
    if(!isMusicLoaded)
        return false;
    isMusicPlaying = false;
    music.stop();
    return true;
}

bool Composition::hasValidPlaylist() 
{
    return within(selection, 0, static_cast<int>(playlists.size()));
}

bool Composition::hasValidTrack() 
{
    return hasValidPlaylist() && currentPlaylist().hasValidTrack();
}

Playlist & Composition::currentPlaylist() 
{
    return playlists[selection];
}

fs::path & Composition::currentTrack() 
{
    return playlists[selection].currentTrack();
}

void Composition::selectPlaylist(int newSelection) 
{
    if(newSelection == selection)
        return;
    unloadMusic();
    selection = newSelection;
    if(hasValidPlaylist())
        selectTrack(currentPlaylist().selection);
}

void Composition::selectTrack(int newSelection) 
{
    if(!hasValidPlaylist() || currentPlaylist().selection == newSelection)
        return;
    bool wasMusicPlaying = isMusicPlaying;
    unloadMusic();
    currentPlaylist().selection = newSelection;
    loadMusic();
    if(shouldAutoPlay && wasMusicPlaying)
        playMusic();
}

void Composition::autoPlayNext() 
{
    if(!hasValidTrack())
        return;
    unloadMusic();
    Playlist & playlist = currentPlaylist();
    if(playlist.selection == playlist.tracks.size()-1) 
    {
        if(shouldShuffle)
            playlist.shuffle();
        playlist.selection = 0;
    } 
    else
        ++playlist.selection;
    loadMusic();
    if(shouldAutoPlay)
        playMusic();
}

bool Composition::swapTrackUp() 
{
    if(!hasValidTrack())
        return false;
    Playlist& playlist = currentPlaylist();
    int newSelection = std::max(playlist.selection-1, 0);
    std::cout << "Swapping " << playlist.selection << " with " << newSelection << std::endl;
    if(newSelection == playlist.selection)
        return false;
    std::swap(playlist.tracks[playlist.selection], playlist.tracks[newSelection]);
    playlist.selection = newSelection;
    playlist.saveToFile();
    return true;
}

bool Composition::swapTrackDown() 
{
    if(!hasValidTrack())
        return false;
    Playlist& playlist = currentPlaylist();
    int newSelection = std::min(playlist.selection+1, static_cast<int>(playlist.tracks.size()-1));
    std::cout << "Swapping " << playlist.selection << " with " << newSelection << std::endl;
    if(newSelection == playlist.selection)
        return false;
    std::swap(playlist.tracks[playlist.selection], playlist.tracks[newSelection]);
    playlist.selection = newSelection;
    playlist.saveToFile();
    return true;
}

bool Composition::removeCurrentTrack() 
{
    bool answer;

    if(!hasValidTrack())
        answer = false;
    else
    {
        bool wasMusicPlaying = isMusicPlaying;
        unloadMusic();
        Playlist & playlist = currentPlaylist();
        playlist.tracks.erase(playlist.tracks.begin() + playlist.selection);
        if(playlist.tracks.size() <= playlist.selection)
            --playlist.selection;
        playlist.saveToFile();
        loadMusic();
        if(shouldAutoPlay && wasMusicPlaying)
            playMusic();
        answer = true;
    }
    return answer;
}

bool Composition::removeCurrentPlaylist() 
{
    if(!hasValidPlaylist())
        return false;
    bool wasMusicPlaying = isMusicPlaying;
    unloadMusic();
    fs::remove(dir / currentPlaylist().filename);
    playlists.erase(playlists.begin() + selection);
    if(playlists.size() <= selection)
        --selection;
    loadMusic();
    if(shouldAutoPlay && wasMusicPlaying)
        playMusic();
    return true;
}

bool isFileExtCorrect(fs::path filepath)
{
    if(filepath.has_extension()) 
    {
        std::string ext = filepath.extension().string();
        std::transform(
            ext.begin(),
            ext.end(),
            ext.begin(),
            [](unsigned char c) 
            {
                return static_cast<char>(std::tolower(c));
            });

        if(ext == ".wav"
            || ext == ".flac"
            || ext == ".mp3")
            return true;
    }
    return false;
}

bool within(int x, int minInc, int maxExc) 
{
    return minInc <= x && x < maxExc;
}