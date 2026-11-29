#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <SFML/Network.hpp>

#include "portable-file-dialogs.h"

#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

#include <iostream>

void resizeApp(sf::RenderWindow& window, float scale);
void toggleMusicPlayback(bool& isPlaying, sf::Music& music, tgui::Button::Ptr button);

int main()
{
    // Constants
    const float DEF_VOLUME{ 50.f };
    const tgui::Layout DEF_BUTTON_WIDTH { 110 };
    const tgui::Layout DEF_BUTTON_HEIGHT{ 75 };


    // Variables 
    float uiScale{ 1.25f };
    
    //

    sf::RenderWindow window(sf::VideoMode({ 200, 200 }), "Music player");
    resizeApp(window, uiScale);

    tgui::Gui gui{ window };
    sf::Music music;

    // Slider
    auto musicSlider = tgui::Slider::create(0, 100);
    musicSlider->setSize(400, 15);
    musicSlider->setPosition(200, 300);
    gui.add(musicSlider);

    if (!music.openFromFile("C:\\Users\\Vladyslav\\Desktop\\01. Key.mp3"))
    {
        std::cerr << "ERROR - music file cannot be opeden\n";
        return -1;
    }
    else
    {
        std::cout << "Music file opened and playing\n";
    }

    music.setVolume(DEF_VOLUME);
    music.play();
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
    tgui::Button::Ptr playback = tgui::Button::create();
    playback->setPosition({ "50%", "75%"});
    playback->setSize(DEF_BUTTON_WIDTH, DEF_BUTTON_HEIGHT);
    playback->setScale(uiScale);
    gui.add(playback);

    playback->onClick([&]()
    {
        //std::cerr << "Button with caption " << text << " was pressed\n";
        toggleMusicPlayback(isPlaying, music, playback);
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
                    toggleMusicPlayback(isPlaying, music, playback);
                }

            }






        }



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

void toggleMusicPlayback(bool& isPlaying, sf::Music& music, tgui::Button::Ptr button)
{
    isPlaying = !isPlaying;
    if (isPlaying)
    {
        std::cout << "Music playing\n";
        music.play();
    }
    else
    {
        std::cout << "Music paused\n";
        music.pause();
    }

    if (isPlaying)
    {
        button->setText("Pause");
    }
    else
    {
        button->setText("Play");
    }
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