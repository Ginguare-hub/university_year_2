#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <SFML/Network.hpp>

#include "portable-file-dialogs.h"

#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>

void resizeApp(sf::RenderWindow& window, float scale);
void toggleMusicPlayback(bool& isPlaying, sf::Music& music, tgui::Button::Ptr button);
int playPickedSoundtrack(sf::Music& music, std::string path, bool& isFileLoaded);
void updateButton(tgui::Button::Ptr button, const sf::Music& music);

int main()
{
    // Constants
    const float DEF_VOLUME{ 50.f };
    const tgui::Layout DEF_BUTTON_WIDTH { 120 };
    const tgui::Layout DEF_BUTTON_HEIGHT{ 50 };


    // Variables 
    float uiScale{ 1.25f };
    
    //

    sf::RenderWindow window(sf::VideoMode({ 200, 200 }), "Music player");
    resizeApp(window, uiScale);

    tgui::Gui gui{ window };
    sf::Music music;
    bool isFileLoaded{ false };

    // Slider
    auto musicSlider = tgui::Slider::create(0, 100);
    musicSlider->setSize(400, 15);
    musicSlider->setPosition(200, 300);
    gui.add(musicSlider);


    music.setVolume(DEF_VOLUME);
    std::cout << "Volume = " << music.getVolume() << "\n";


    // Portable file dialog, crossplatform
    //auto files = pfd::open_file(
    //    "Select music",
    //    "",
    //    {
    //        "Music files", "*.mp3 *.wav *.flac",
    //        "All files", "*"
    //    },
    //    pfd::opt::multiselect
    //).result();
    
    bool isPlaying{ true };

    // Playback Button
    tgui::Button::Ptr playbackButton = tgui::Button::create();
    playbackButton->setPosition({ "50%", "75%"});
    playbackButton->setSize(DEF_BUTTON_WIDTH, DEF_BUTTON_HEIGHT);
    playbackButton->setScale(uiScale);
    playbackButton->setText("Pause");
    gui.add(playbackButton);
    updateButton(playbackButton, music);

    playbackButton->onClick([&]()
    {
        //std::cerr << "Button with caption " << text << " was pressed\n";
        if (isFileLoaded)
        {
            toggleMusicPlayback(isPlaying, music, playbackButton);
        }
    });

    tgui::Button::Ptr pickSoundtrackButton = tgui::Button::create();
    pickSoundtrackButton->setPosition({ "10%", "10%" });
    pickSoundtrackButton->setSize(DEF_BUTTON_WIDTH, DEF_BUTTON_HEIGHT);
    pickSoundtrackButton->setScale(uiScale);
    pickSoundtrackButton->setText("Pick soundtrack");
    gui.add(pickSoundtrackButton);

    pickSoundtrackButton->onClick([&]()
    {
        // Portable file dialog, crossplatform
        std::vector<std::string> files = pfd::open_file(
            "Select music",
            "",                      // Поискать автозапуск с папки "Музыка"
            {
                "Music files", "*.mp3 *.wav *.flac",
                "All files", "*"
            },
            pfd::opt::multiselect
        ).result();

        if (!files.empty())
        {
            std::cout << "User selected file: \"" << files[0] << "\"\n";
            if (playPickedSoundtrack(music, files[0], isFileLoaded))
            {
                music.play();
            }

        }

        // directory and playlists
        std::filesystem::path playlist = "playlists\\playlist1.txt";
        std::filesystem::create_directories(playlist.parent_path());
        std::ofstream out(playlist);
        std::cout << "PATH: "  << playlist << "\n";

        if (!out)
        {
            std::cerr << "ERROR: file of playlist is not opened correctly\n";
        }
        else
        {
            for (std::string s : files)
                out << s << "\n";
        }

            

        updateButton(playbackButton, music);
    });

    while (window.isOpen())
    {

        while (const std::optional event = window.pollEvent())
        {

            gui.handleEvent(*event);

            if (event->is<sf::Event::Closed>())
            {
                std::cout << "=== Closing ===\n";
                music.stop();
                window.close();
            }

            if (event->is<sf::Event::KeyPressed>())
            {
                // Writes scancode of the key in independent from keyboard layout
                if (const auto* key = event->getIf<sf::Event::KeyPressed>())
                {
                    std::cout << "Key pressed - "
                        << sf::Keyboard::getDescription(key->scancode).toAnsiString()
                        << '\n';
                }


                if (event->getIf<sf::Event::KeyPressed>()->code == sf::Keyboard::Key::Space)
                {
                    if (isFileLoaded)
                    {
                        toggleMusicPlayback(isPlaying, music, playbackButton);
                    }
                }

            }

        }


        // Slider slides
        if (music.getDuration().asSeconds() > 0)
        {
            float progress =
                music.getPlayingOffset().asSeconds() /
                music.getDuration().asSeconds() * 100.f;

            musicSlider->setValue(progress);
        }

        window.clear();
        gui.draw();
        window.display();
    }

    return 0;
}

int playPickedSoundtrack(sf::Music& music, std::string path, bool &isFileLoaded)
{
    if (!music.openFromFile(path))
    {
        //isFileLoaded = false;
        std::cerr << "ERROR - music file cannot be opeden\n";
        return -1;
    }
    isFileLoaded = true;
    std::cout << "Music file opened and playing\n";
    music.play();

    return 0;
}

void resizeApp(sf::RenderWindow& window, float scale)
{
    const int DEF_WIDTH { 960 };
    const int DEF_HEIGHT{ 540 };
    
    sf::Vector2u newSize{
        static_cast<unsigned int>(DEF_WIDTH * scale),
        static_cast<unsigned int>(DEF_HEIGHT * scale)
    };
    
    window.setSize(newSize);
}

void updateButton(tgui::Button::Ptr button, const sf::Music& music)
{
    if (music.getStatus() == sf::SoundSource::Status::Playing)
    {
        button->setText("Pause");
        std::cout << "Button updated - \"Pause\"\n";
    }
    else
    {
        button->setText("Play");
        std::cout << "Button updated - \"Play\"\n";
    }
}

void toggleMusicPlayback(bool& isPlaying, sf::Music& music, tgui::Button::Ptr button)
{
    if (music.getStatus() != sf::SoundSource::Status::Playing)
    {
        isPlaying = !isPlaying;
        music.play();
        std::cout << "Music playing\n";
    }
    else
    {
        isPlaying = !isPlaying;
        std::cout << "Music paused\n";
        music.pause();
    }

    updateButton(button, music);
}

class AppSettings
{
public:

    void setScale(float scale)
    {
        uiScale = scale;
    }

    float getScale() const
    {
        return uiScale;
    }

private:
    float uiScale{ 1.0f };
    const float MAX_UI_SCALE{ 2.f };
};

class Button
{

public:

private:

};