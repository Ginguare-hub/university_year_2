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
#include <ranges>
#include <algorithm>
#include <random>

namespace fs = std::filesystem;

bool isFileExtCorrect(fs::path filepath);

const fs::path compositionDir = "playlists";
std::random_device rd;
std::mt19937 RNG(rd());

bool isMusicLoaded{ false };
bool shouldAutoPlay{ false };
bool shouldForceProgressSlider{ true };

class Playlist {
public:
    std::string name;                   // Хранит название файла и его расширение (обычно .txt)
    std::vector<std::string> list;
    int selection{ 0 };

    Playlist(std::string name) :
        name{ name }
    {
        std::ifstream file(compositionDir / name);
        if (!file.is_open())
            throw "File failed to load!";

        std::string line;
        while (std::getline(file, line))
        {
            if (isFileExtCorrect(line))
                list.push_back(line);
        }
        auto last = std::unique(list.begin(), list.end());
		list.erase(last, list.end());
    }

    void shuffle() {
        std::shuffle(list.begin(), list.end(), RNG);
    }

    void loadMusic(sf::Music& music, bool shouldMusicPlay = false) {
        if (0 > selection || selection >= list.size())
            return;
        bool success = music.openFromFile(list[selection]);
        shouldAutoPlay = shouldMusicPlay;
        // TODO: determine behavior on failure to load
    }

    void select(sf::Music& music, int selection) {
        if (selection < 0 || selection >= list.size())
            return;
        this->selection = selection;
        loadMusic(music);
    }

    void selectNext(sf::Music& music, bool shuffleAtEnd = true) {
        //std::cout << "Next!" << std::endl;
        ++selection;
        if (selection >= list.size() && shuffleAtEnd) {
            shuffle();
            selection = 0;
        }
        loadMusic(music, true);
    }

    int removeSelection() {
        if (0 <= selection && selection < list.size())
            list.erase(list.begin() + selection);
        if (0 <= selection && selection >= list.size())
            --selection;
        return selection;
    }

    void saveToFile() {
        std::ofstream file(compositionDir / name);
        if (!file.is_open())
            throw "File failed to load!";
        for (const std::string& entry : list)
            file << entry << std::endl;
    }
private:
};

using Composition = std::vector<Playlist>;
Composition composition;

void loadPlaylists() {
    if (!fs::is_directory(compositionDir))
        fs::create_directories(compositionDir);

    for (const auto& entry : fs::directory_iterator(compositionDir))
    {
        if (entry.is_regular_file() )
        {
            composition.emplace_back(entry.path().filename().string());
        }

    }
}

template<typename T>
void setFocusBehavior(T& widget);
template<typename T>
void setMouseHoverBehavior(T& widget);


int main()
{
    loadPlaylists();

    //tgui::Theme blackTheme{ "TGUI/themes/Black.txt" };

    sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Music player");
    tgui::Gui gui{ window };
    sf::Music music;
    music.setVolume(50.f);

    window.setFramerateLimit( 30 );

    tgui::Slider::Ptr progressSlider = tgui::Slider::create(0., 100.);
    tgui::Slider::Ptr volumeSlider = tgui::Slider::create(0., 100.);
    tgui::Button::Ptr playbackButton = tgui::Button::create("play");
    tgui::Button::Ptr addPlaylistButton = tgui::Button::create("add playlist");
    tgui::Button::Ptr removePlaylistButton = tgui::Button::create("remove playlist");
    tgui::Button::Ptr addTrackButton = tgui::Button::create("add track(s)");
    tgui::Button::Ptr removeTrackButton = tgui::Button::create("remove track");
    tgui::ListBox::Ptr compositionListBox = tgui::ListBox::create();
    tgui::ListBox::Ptr playlistListBox = tgui::ListBox::create();
	tgui::Button::Ptr shiftUpButton = tgui::Button::create("up");
    tgui::Button::Ptr shiftDownButton = tgui::Button::create("down");
	tgui::Button::Ptr musicBackwardButton = tgui::Button::create("-10");
	tgui::Button::Ptr musicForwardButton = tgui::Button::create("+10");
    tgui::Button::Ptr musicNextButton = tgui::Button::create(">");

    tgui::Label::Ptr volumeLabel = tgui::Label::create("0");

    // Set Positions
    progressSlider->setPosition({ "0", "parent.size-100" });
    progressSlider->setSize({ "100%", "10" });

    volumeSlider->setPosition({ "80%", "parent.size-50" });
    volumeSlider->setSize({ "15%", "8" });
    volumeSlider->setValue(music.getVolume());

    playbackButton->setOrigin({ 0.5, 0.5 });
    playbackButton->setPosition({ "50%", "parent.size-50" });
    playbackButton->setSize(120, 50);

	musicBackwardButton->setOrigin({ 0.5, 0.5 });
	musicBackwardButton->setPosition({ "50%-60", "parent.size-50" });
	musicBackwardButton->setSize(50, 50);

	musicForwardButton->setOrigin({ 0.5, 0.5 });
	musicForwardButton->setPosition({ "50%+60", "parent.size-50" });
	musicForwardButton->setSize(50, 50);

    musicNextButton->setOrigin({ 0.5, 0.5 });
    musicNextButton->setPosition({ "50%+120", "parent.size-50" });
    musicNextButton->setSize(50, 50);

    addPlaylistButton->setPosition({ "0%", "parent.size-200" });
    addPlaylistButton->setSize({ "25%", "50" });

    removePlaylistButton->setPosition({ "25%", "parent.size-200" });
    removePlaylistButton->setSize({ "25%", "50" });

    addTrackButton->setPosition({ "50%", "parent.size-200" });
    addTrackButton->setSize({ "25%", "50" });

    removeTrackButton->setPosition({ "75%", "parent.size-200" });
    removeTrackButton->setSize({ "25%", "50" });

    compositionListBox->setPosition({ "0%", "0%" });
    compositionListBox->setSize({ "50%", "parent.size-200" });

    playlistListBox->setPosition({ "50%", "0%" });
    playlistListBox->setSize({ "50%", "parent.size-200" });

	shiftUpButton->setPosition({ "75%", "parent.size-150" });
	shiftUpButton->setSize({ "12.5%", "50" });

	shiftDownButton->setPosition({ "75% + 12.5%", "parent.size-150" });
	shiftDownButton->setSize({ "12.5%", "50" });

    volumeLabel->setOrigin(0.5, 0.5);
    volumeLabel->setPosition({ tgui::bindLeft(volumeSlider) + tgui::bindWidth(volumeSlider) / 2.0f, tgui::bindTop(volumeSlider) - 15 });
    volumeLabel->getRenderer()->setTextColor(sf::Color::White);
    volumeLabel->setText(std::to_string(static_cast<int>(music.getVolume())) + "%");
    //

    // Add to gui
    gui.add(progressSlider);
    gui.add(volumeSlider);
    gui.add(playbackButton);
    gui.add(addPlaylistButton);
    gui.add(removePlaylistButton);
    gui.add(addTrackButton);
    gui.add(removeTrackButton);
    gui.add(compositionListBox);
    gui.add(playlistListBox);
    gui.add(shiftUpButton);
    gui.add(shiftDownButton);
	gui.add(musicBackwardButton);
	gui.add(musicForwardButton);
    gui.add(musicNextButton);

    gui.add(volumeLabel);

    progressSlider->setFocusable(false);

    volumeSlider->setFocusable(true);
    setFocusBehavior(volumeSlider);
    setMouseHoverBehavior(volumeSlider);

    playbackButton->setFocusable(true);
    setFocusBehavior(playbackButton);
    setMouseHoverBehavior(playbackButton);

    addPlaylistButton->setFocusable(true);
    setFocusBehavior(addPlaylistButton);
    setMouseHoverBehavior(addPlaylistButton);

    removePlaylistButton->setFocusable(true);
    setFocusBehavior(removePlaylistButton);
    setMouseHoverBehavior(removePlaylistButton);

    addTrackButton->setFocusable(true);
    setFocusBehavior(addTrackButton);
    setMouseHoverBehavior(addTrackButton);

    removeTrackButton->setFocusable(true);
    setFocusBehavior(removeTrackButton);
    setMouseHoverBehavior(removeTrackButton);

    compositionListBox->setFocusable(true);
    setFocusBehavior(compositionListBox);
    setMouseHoverBehavior(compositionListBox);

    playlistListBox->setFocusable(true);
    setFocusBehavior(playlistListBox);
    setMouseHoverBehavior(playlistListBox);

	shiftUpButton->setFocusable(true);
	setFocusBehavior(shiftUpButton);
	setMouseHoverBehavior(shiftUpButton);

	shiftDownButton->setFocusable(true);
	setFocusBehavior(shiftDownButton);
	setMouseHoverBehavior(shiftDownButton);

    volumeLabel->setFocusable(false);





    // Refresher functions
    auto refreshPlaybackButton = [&]() {
        if (music.getStatus() == sf::SoundSource::Status::Playing) {
            playbackButton->setText("pause");
        }
        else {
            playbackButton->setText("play");
        }
    };
    auto refreshPlaylistListBox = [&]() {
        auto scrollValue = playlistListBox->getScrollbar()->getValue();
        int index = compositionListBox->getSelectedItemIndex();
        bool isAnyItemAdded{ false };
        playlistListBox->setEnabled(false);
        playlistListBox->removeAllItems();
        if (index == -1) {
            playlistListBox->setEnabled(true);
            return;
        }
        for (const std::string& entry : composition[index].list) {
            fs::path filepath{ entry };
            //std::cout << filepath.filename().string() << "\n";
            playlistListBox->addItem(filepath.filename().string());  
            isAnyItemAdded = true;
            std::cout << "Valid - " << filepath.filename().string() << "\n";
        }
        std::cout << composition[index].selection << "\n";

        playlistListBox->setSelectedItemByIndex(composition[index].selection);
        composition[index].loadMusic(music);
        isMusicLoaded = true;
        playlistListBox->setEnabled(true);
        refreshPlaybackButton();
        playlistListBox->getScrollbar()->setValue(scrollValue);
    };
    auto refreshCompositionListBox = [&]() {
        compositionListBox->removeAllItems();
        for (const Playlist& playlist : composition)
            compositionListBox->addItem(playlist.name);
        refreshPlaylistListBox();
        };
    auto refreshProgressSlider = [&]() {
        if (!shouldForceProgressSlider)
            return;
        if (music.getDuration().asSeconds() > 0)
            progressSlider->setValue(music.getPlayingOffset().asSeconds() /
                music.getDuration().asSeconds() * 100.f);
        else
            progressSlider->setValue(0);
        };

    refreshCompositionListBox();
    refreshProgressSlider();


    // Event handlers
    compositionListBox->onItemSelect(
        [&](int index) {
            //std::cout << "selected playlist" << std::endl;
            isMusicLoaded = false;
            shouldAutoPlay = false;
            music.stop();
            refreshPlaylistListBox();
        }
    );
    playlistListBox->onItemSelect(
        [&](int index) {
            if (!playlistListBox->isEnabled())
                return;
            isMusicLoaded = false;
            shouldAutoPlay = false;
            music.stop();
            if (index == -1) {
                return;
            }
            int indexOfPlaylist = compositionListBox->getSelectedItemIndex();
            if (indexOfPlaylist == -1) {
                return;
            }
            //std::cout << "selecting " << index << std::endl;
            composition[indexOfPlaylist].select(music, index);
            isMusicLoaded = true;
            refreshPlaybackButton();
        }
    );

    auto playbackButtonClick = [&]() {
        if (!isMusicLoaded)
            return;
        if (music.getStatus() != sf::SoundSource::Status::Playing) {
            shouldAutoPlay = true;
            music.play();
            //std::cout << "Music playing\n";
        }
        else {
            shouldAutoPlay = false;
            music.pause();
            //std::cout << "Music paused\n";
        }
        refreshPlaybackButton();
        };
    playbackButton->onClick(playbackButtonClick);

    musicBackwardButton->onClick(
        [&]() {
            music.setPlayingOffset(music.getPlayingOffset() - sf::milliseconds(10000));
        }
    );
	musicForwardButton->onClick(
		[&]() {
			music.setPlayingOffset(music.getPlayingOffset() + sf::milliseconds(10000));
		}
	);
    musicNextButton->onClick(
        [&]() {
            int indexOfPlaylist = compositionListBox->getSelectedItemIndex();
            if (indexOfPlaylist == -1)
                return;
            composition[indexOfPlaylist].selectNext(music);
        }
    );

    addPlaylistButton->onClick(
        [&]()
        {
            std::string name;
            name = "New Playlist (" + std::to_string(composition.size()) + ").txt";
                                        // Обработать если имеется файл с таким же названием
            std::ofstream file(compositionDir / name);
            file.close();
            composition.push_back(Playlist(name));
            refreshCompositionListBox();
        }
    );
    removePlaylistButton->onClick(
        [&]() {
            int indexOfPlaylist = compositionListBox->getSelectedItemIndex();
            if (indexOfPlaylist == -1)
                return;
            fs::remove(compositionDir / composition[indexOfPlaylist].name);
            compositionListBox->setEnabled(false);
            if (0 <= indexOfPlaylist && indexOfPlaylist < composition.size())
                composition.erase(composition.begin() + indexOfPlaylist);
            if (0 <= indexOfPlaylist && indexOfPlaylist >= composition.size())
                --indexOfPlaylist;
            compositionListBox->setSelectedItemByIndex(indexOfPlaylist);
            compositionListBox->setEnabled(true);
            shouldAutoPlay = false;
            isMusicLoaded = false;
            music.stop();
            refreshCompositionListBox();
        }
    );

    addTrackButton->onClick(
        [&]() {
            int indexOfPlaylist = compositionListBox->getSelectedItemIndex();
            if (indexOfPlaylist == -1)
                return;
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

            Playlist& playlist = composition[indexOfPlaylist];

            if (!files.empty()) {
                for (const auto& entry : files) {
                    fs::path filepath = entry;
                    if (isFileExtCorrect(entry))
                    {   
                        std::cout << "User selected file: \"" << entry << "\"\n";
						playlist.list.push_back(entry);
                    }
                    else
                    {
                        std::cerr << "ERROR: File was declined (wrong file extension or is a copy of exist file): \"" << entry << "\"\n";
                    }
                }
                auto last = std::unique(playlist.list.begin(), playlist.list.end());
				playlist.list.erase(last, playlist.list.end());
				playlist.saveToFile();
                refreshPlaylistListBox();
            }
        }
    );
    removeTrackButton->onClick(
        [&]() {
            int indexOfPlaylist = compositionListBox->getSelectedItemIndex();
            if (indexOfPlaylist == -1)
                return;
            playlistListBox->setEnabled(false);

            playlistListBox->setSelectedItemByIndex(
                composition[indexOfPlaylist].removeSelection()
            );
            playlistListBox->setEnabled(true);
            shouldAutoPlay = false;
            isMusicLoaded = false;
            music.stop();
            composition[indexOfPlaylist].saveToFile();
            refreshPlaylistListBox();
        }
    );

    auto shiftTrackUp = [&]() {
        int index = playlistListBox->getSelectedItemIndex();
        if (index == -1)
            return;
		int indexOfPlaylist = compositionListBox->getSelectedItemIndex();
		if (indexOfPlaylist == -1)
			return;
        Playlist& playlist = composition[indexOfPlaylist];
        //auto scrollValue = playlistListBox->getScrollbar()->getValue();
        int newIndex = index > 0 ? index - 1 : index;
        std::swap(playlist.list[index], playlist.list[newIndex]);
        playlist.selection = newIndex;
        playlistListBox->setEnabled(false);
        playlistListBox->setSelectedItemByIndex(newIndex);
		playlistListBox->setEnabled(true);
        playlist.saveToFile();
        refreshPlaylistListBox();
        //playlistListBox->getScrollbar()->setValue(scrollValue);
    };
	auto shiftTrackDown = [&]() {
		int index = playlistListBox->getSelectedItemIndex();
		if (index == -1)
			return;
		int indexOfPlaylist = compositionListBox->getSelectedItemIndex();
		if (indexOfPlaylist == -1)
			return;
		Playlist& playlist = composition[indexOfPlaylist];
        //auto scrollValue = playlistListBox->getScrollbar()->getValue();
		int newIndex = index < playlist.list.size()-1 ? index + 1 : index;
		std::swap(playlist.list[index], playlist.list[newIndex]);
		playlist.selection = newIndex;
		playlistListBox->setEnabled(false);
		playlistListBox->setSelectedItemByIndex(newIndex);
		playlistListBox->setEnabled(true);
		playlist.saveToFile();
		refreshPlaylistListBox();
        //playlistListBox->getScrollbar()->setValue(scrollValue);
	};
    shiftUpButton->onClick(shiftTrackUp);
    shiftDownButton->onClick(shiftTrackDown);

    progressSlider->onPositionChange(
        [&]() {
            if (isMusicLoaded)
                music.setPlayingOffset(music.getDuration() *
                    progressSlider->getValue() /
                    100.f);
            refreshProgressSlider();
        }
    );
    volumeSlider->onValueChange(
        [volumeSlider, &volumeLabel, &music](float volume) {
            music.setVolume(volume);
            volumeLabel->setText(std::to_string(static_cast<int>(volume)) + "%");
        }
    );


    // Main cycle
    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            gui.handleEvent(*event);

            if (event->is<sf::Event::Closed>()) {
                std::cout << "=== Closing ===" << std::endl;
                music.stop();
                window.close();
            }

            if (event->is<sf::Event::KeyPressed>()) {
                // Writes scancode of the key independent from keyboard layout
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    std::cout << "Key pressed: "
                        << sf::Keyboard::getDescription(key->scancode).toAnsiString()
                        << std::endl;
                }

                if (event->getIf<sf::Event::KeyPressed>()->code == sf::Keyboard::Key::Space)
                    playbackButtonClick();
            }
        }

        if (music.getStatus() != sf::Music::Status::Playing && shouldAutoPlay) {
            int indexOfPlaylist = compositionListBox->getSelectedItemIndex();
            if (indexOfPlaylist != -1) {
                composition[indexOfPlaylist].selectNext(music);
                refreshPlaylistListBox();
                music.play();
            }
        }
        refreshProgressSlider();

        window.clear();
        gui.draw();
        window.display();
    }

    return 0;
}





bool isFileExtCorrect(fs::path filepath)
{
    if (filepath.has_extension())
    {
        std::string ext = filepath.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if (filepath.extension().string() == ".wav"
            || filepath.extension().string() == ".flac"
            || filepath.extension().string() == ".mp3")
            return true;
    }
    return false;
}

template<typename T>
void setFocusBehavior(T& widget)
{
    widget->onFocus(
        [widget]()
        {
            widget->getRenderer()->setBorders(2);
            widget->getRenderer()->setBorderColor(tgui::Color::Red);
            //widget->getRenderer()->setBorderColorHover(tgui::Color::Red);
        }
    );
    widget->onUnfocus(
        [widget]()
        {
            widget->getRenderer()->setBorders(1);
            widget->getRenderer()->setBorderColor(tgui::Color::Black);
            //widget->getRenderer()->setBorderColorHover(tgui::Color::Black);
        }
    );
}

template<typename T>
void setMouseHoverBehavior(T& widget)
{
    widget->onMouseEnter(
        [widget]()
        {
            widget->getRenderer()->setBorders(2);
            widget->getRenderer()->setBorderColor(tgui::Color::Magenta);
            //widget->getRenderer()->setBorderColorHover(tgui::Color::Magenta);
        }
    );
    widget->onMouseLeave(
        [widget]()
        {
            widget->getRenderer()->setBorders(1);
            widget->getRenderer()->setBorderColor(tgui::Color::Black);
            //widget->getRenderer()->setBorderColorHover(tgui::Color::Black);
        }
    );
}