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

import Composition;

namespace fs = std::filesystem;

const fs::path dir = "playlists";

bool isMusicLoaded{ false };
bool shouldAutoPlay{ false };
bool shouldForceProgressSlider{ true };

//template<typename T>
//void setFocusBehavior(T& widget);
//template<typename T>
//void setMouseHoverBehavior(T& widget);
template<typename Ptr>
void applyBorderStyle(const Ptr& widget);
void applyCheckBoxStyle(const tgui::CheckBox::Ptr& cb);


int main()
{
    Composition composition;

    sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Music player");
    window.setFramerateLimit(30);
    window.setMinimumSize(sf::Vector2u{ 600, 300 });
    tgui::Gui gui{ window };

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
    tgui::Group::Ptr checkBoxes = tgui::Group::create();
    tgui::CheckBox::Ptr replayCheck = tgui::CheckBox::create("replay");
    tgui::CheckBox::Ptr autoPlayCheck = tgui::CheckBox::create("autoplay");
    tgui::CheckBox::Ptr shuffleCheck = tgui::CheckBox::create("shuffle");

    // <TEST>
    tgui::Label::Ptr trackLabel = tgui::Label::create("No track selected");
    tgui::Label::Ptr timeLabel = tgui::Label::create("00:00 / 00:00");
    tgui::Label::Ptr statusLabel = tgui::Label::create("Stopped");

    trackLabel->getRenderer()->setTextColor(sf::Color::White);
    timeLabel->getRenderer()->setTextColor(sf::Color::White);
    statusLabel->getRenderer()->setTextColor(sf::Color::White);

    gui.add(trackLabel);
    gui.add(timeLabel);
    gui.add(statusLabel);

    auto formatTime = [](float secondsTotal) -> std::string {
        const int s = std::max(0, static_cast<int>(secondsTotal));
        const int m = s / 60;
        const int sec = s % 60;
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", m, sec);
        return buf;
        };

    auto refreshTrackInfo = [&]() {
        if (composition.hasValidTrack())
        {
            trackLabel->setText(composition.currentTrack().filename().string());
            const float cur = composition.music.getPlayingOffset().asSeconds();
            const float dur = composition.music.getDuration().asSeconds();
            timeLabel->setText(formatTime(cur) + " / " + formatTime(dur));
        }
        else
        {
            trackLabel->setText("No track selected");
            timeLabel->setText("00:00 / 00:00");
        }

        switch (composition.music.getStatus()) {
            case sf::SoundSource::Status::Playing: statusLabel->setText("Playing"); break;
            case sf::SoundSource::Status::Paused:  statusLabel->setText("Paused");  break;
            default:                               statusLabel->setText("Stopped"); break;
        }

        std::string title = "Audioplayer";
        if (composition.hasValidTrack())
            title += " - " + composition.currentTrack().filename().string();
        window.setTitle(title);
        };
    // </TEST>

    // Set UI layout
    progressSlider->setPosition({ "0", "parent.size-100" });
    progressSlider->setSize({ "100%", "10" });

    volumeSlider->setPosition({ "80%", "parent.size-50" });
    volumeSlider->setSize({ "15%", "9" });
    volumeSlider->setValue(composition.music.getVolume());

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
    addTrackButton->setSize({ "20%", "50" });

    removeTrackButton->setPosition({ "70%", "parent.size-200" });
    removeTrackButton->setSize({ "20%", "50" });

    compositionListBox->setPosition({ "0%", "0%" });
    compositionListBox->setSize({ "50%", "parent.size-200" });

    playlistListBox->setPosition({ "50%", "0%" });
    playlistListBox->setSize({ "50%", "parent.size-200" });

    shiftUpButton->setPosition({ "90%", "parent.size-200" });
    shiftUpButton->setSize({ "10%", "25" });

    shiftDownButton->setPosition({ "90%", "parent.size-175" });
    shiftDownButton->setSize({ "10%", "25" });

    volumeLabel->setOrigin(0.5, 0.5);
    volumeLabel->setPosition({ tgui::bindLeft(volumeSlider) + tgui::bindWidth(volumeSlider) / 2.0f, tgui::bindTop(volumeSlider) - 17 });
    volumeLabel->getRenderer()->setTextColor(sf::Color::White);
    volumeLabel->setText(std::to_string((int)composition.music.getVolume()) + "%");
    volumeLabel->setTextSize(16);

    checkBoxes->setPosition({ "0%", "parent.size-50" });
    checkBoxes->setSize(100, 50);

    replayCheck->setPosition(0, 0);
    autoPlayCheck->setPosition(0, 15);
    shuffleCheck->setPosition(0, 30);

    trackLabel->setOrigin(0, 0.5);
    trackLabel->setPosition("1%", "parent.size-120");
    trackLabel->setTextSize(22);
    timeLabel->setOrigin(1, 0.5);
    timeLabel->setPosition("parent.size-10", "parent.size-120");
    timeLabel->setTextSize(16);
    statusLabel->setOrigin(0, 0.5);
    statusLabel->setPosition("1%", "parent.size-70");
    statusLabel->setTextSize(16);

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
    gui.add(checkBoxes);
    checkBoxes->add(replayCheck);
    checkBoxes->add(autoPlayCheck);
    checkBoxes->add(shuffleCheck);

    progressSlider->setFocusable(false);

    volumeSlider->setFocusable(true);
    applyBorderStyle(volumeSlider);

    playbackButton->setFocusable(true);
    applyBorderStyle(playbackButton);

    addPlaylistButton->setFocusable(true);
    removePlaylistButton->setFocusable(true);
    applyBorderStyle(addPlaylistButton);
    applyBorderStyle(removePlaylistButton);

    addTrackButton->setFocusable(true);
    removeTrackButton->setFocusable(true);
    applyBorderStyle(addTrackButton);
    applyBorderStyle(removeTrackButton);

    compositionListBox->setFocusable(true);
    playlistListBox->setFocusable(true);
    applyBorderStyle(playlistListBox);
    applyBorderStyle(compositionListBox);

    shiftUpButton->setFocusable(true);
    shiftDownButton->setFocusable(true);
    applyBorderStyle(shiftUpButton);
    applyBorderStyle(shiftDownButton);

    musicBackwardButton->setFocusable(true);
    musicForwardButton->setFocusable(true);
    applyBorderStyle(musicBackwardButton);
    applyBorderStyle(musicForwardButton);

    musicNextButton->setFocusable(true);
    applyBorderStyle(musicNextButton);

    replayCheck->setFocusable(true);
    autoPlayCheck->setFocusable(true);
    shuffleCheck->setFocusable(true);
    applyCheckBoxStyle(replayCheck);
    applyCheckBoxStyle(autoPlayCheck);
    applyCheckBoxStyle(shuffleCheck);

    volumeLabel->setFocusable(false);

    // Refresher functions
    auto refreshPlaybackButton = [&]() {
        playbackButton->setText(
            composition.music.getStatus() == sf::SoundSource::Status::Playing ?
            "pause" :
            "play"
        );
    };
    auto refreshPlaylistListBox = [&]() {
        auto scrollValue = playlistListBox->getScrollbar()->getValue();
        playlistListBox->setEnabled(false);
        playlistListBox->removeAllItems();
        if (!composition.hasValidPlaylist()) {
            playlistListBox->setEnabled(true);
            return;
        }
        for (const fs::path& entry : composition.currentPlaylist().tracks)
            playlistListBox->addItem(entry.filename().string());
        playlistListBox->setSelectedItemByIndex(composition.currentPlaylist().selection);
        playlistListBox->getScrollbar()->setValue(scrollValue);
        playlistListBox->setEnabled(true);
        refreshPlaybackButton();
        };
    auto refreshCompositionListBox = [&]() {
        compositionListBox->setEnabled(false);
        compositionListBox->removeAllItems();
        for (const Playlist& playlist : composition.playlists)
            compositionListBox->addItem(playlist.filename);
        compositionListBox->setSelectedItemByIndex(composition.selection);
        compositionListBox->setEnabled(true);
        refreshPlaylistListBox();
    };
    auto refreshProgressSlider = [&]() {
        if (!shouldForceProgressSlider)
            return;
        sf::Music& music = composition.music;
        progressSlider->setValue(
            music.getDuration().asSeconds() > 0 ?
            (music.getPlayingOffset().asSeconds() /
                music.getDuration().asSeconds() * 100.f) :
            0
        );
    };

    refreshCompositionListBox();
    refreshProgressSlider();


    // Event handlers
    compositionListBox->onItemSelect(
        [&](int index) {
            if (!compositionListBox->isEnabled())
                return;
            composition.selectPlaylist(index);
            refreshPlaylistListBox();
        }
    );
    playlistListBox->onItemSelect(
        [&](int index) {
            if (!playlistListBox->isEnabled())
                return;
            composition.selectTrack(index);
            refreshPlaybackButton();
        }
    );

    auto playbackButtonClick = [&]() {
        if (composition.isMusicPlaying)
            composition.pauseMusic();
        else
            composition.playMusic();
        refreshPlaybackButton();
        };
    playbackButton->onClick(playbackButtonClick);

    musicBackwardButton->onClick(
        [&]() {
            composition.music.setPlayingOffset(std::max(
                composition.music.getPlayingOffset() - sf::milliseconds(10000),
                sf::milliseconds(0)));
        }
    );
    musicForwardButton->onClick(
        [&]() {
            composition.music.setPlayingOffset(std::min(
                composition.music.getPlayingOffset() + sf::milliseconds(10000),
                composition.music.getDuration() - sf::milliseconds(1)));
        }
    );
    musicNextButton->onClick(
        [&]() {
            composition.autoPlayNext();
            refreshPlaylistListBox();
        }
    );

    addPlaylistButton->onClick(
        [&]()
        {
            std::string filename = "New Playlist (" + std::to_string(composition.playlists.size()) + ").txt";
            // Обработать если имеется файл с таким же названием
            std::ofstream file(composition.dir / filename);
            file.close();
            composition.playlists.emplace_back(&composition, filename);
            refreshCompositionListBox();
        }
    );
    removePlaylistButton->onClick(
        [&]() {
            composition.removeCurrentPlaylist();
            refreshCompositionListBox();
        }
    );

    addTrackButton->onClick(
        [&]() {
            if (!composition.hasValidPlaylist())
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

            if (!files.empty()) {
                Playlist& playlist = composition.currentPlaylist();
                for (const auto& entry : files) {
                    fs::path filepath = entry;
                    if (isFileExtCorrect(entry)) {
                        std::cout << "User added file: \"" << entry << "\"\n";
                        playlist.tracks.push_back(entry);
                    }
                    else {
                        std::cerr << "ERROR: File was declined (wrong file extension or is a copy of exist file): \"" << entry << "\"\n";
                    }
                }
                //auto last = std::unique(playlist.tracks.begin(), playlist.tracks.end());
                //playlist.tracks.erase(last, playlist.tracks.end());
                playlist.saveToFile();
                refreshPlaylistListBox();
            }
        }
    );
    removeTrackButton->onClick(
        [&]() {
            composition.removeCurrentTrack();
            refreshPlaylistListBox();
        }
    );

    auto shiftTrackUp = [&]() {
            if (!composition.swapTrackUp())
                return;
            playlistListBox->setEnabled(false);
            playlistListBox->setSelectedItemByIndex(composition.currentPlaylist().selection);
            playlistListBox->setEnabled(true);
            refreshPlaylistListBox();
        };
    auto shiftTrackDown = [&]() {
            if (!composition.swapTrackDown())
                return;
            playlistListBox->setEnabled(false);
            playlistListBox->setSelectedItemByIndex(composition.currentPlaylist().selection);
            playlistListBox->setEnabled(true);
            refreshPlaylistListBox();
        };
    shiftUpButton->onClick(shiftTrackUp);
    shiftDownButton->onClick(shiftTrackDown);

    progressSlider->onPositionChange(
        [&]() {
            auto& music = composition.music;
            if (isMusicLoaded)
                music.setPlayingOffset(
                    music.getDuration() *
                    progressSlider->getValue() /
                    100.f);
            refreshProgressSlider();
        }
    );
    volumeSlider->onValueChange(
        [&](float volume) {
            composition.music.setVolume(volume);
            volumeLabel->setText(std::to_string(static_cast<int>(volume)) + "%");
        }
    );

    // For some reason, tgui::CheckBox::isChecked() is reversed
    replayCheck->onChange([&](bool checked) {
            composition.music.setLooping(checked);
        });

    autoPlayCheck->onChange([&](bool checked) {
            composition.shouldAutoPlay = checked;
        });

    shuffleCheck->onChange([&](bool checked) {
            composition.shouldShuffle = checked;
        });


    // Main cycle
    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            gui.handleEvent(*event);

            if (event->is<sf::Event::Closed>()) {
                std::cout << "=== Closing ===" << std::endl;
                composition.unloadMusic();
                window.close();
            }

            if (event->is<sf::Event::KeyPressed>()) {
                // Writes scancode of the key independent from keyboard layout
                const auto* key = event->getIf<sf::Event::KeyPressed>();
                if (key && true) {
                    std::cout
                        << "Key pressed: "
                        << sf::Keyboard::getDescription(key->scancode).toAnsiString()
                        << std::endl;
                }

                switch (key->code) {
                case(sf::Keyboard::Key::Space):
                    playbackButtonClick();
                    break;
                case(sf::Keyboard::Key::Backspace):
                    composition.stopMusic();
                    break;
                case(sf::Keyboard::Key::PageUp):
                    composition.swapTrackUp();
                    break;
                case(sf::Keyboard::Key::PageDown):
                    composition.swapTrackDown();
                    break;
                case(sf::Keyboard::Key::Left):
                    musicBackwardButton->onClick.emit(musicBackwardButton.get(), tgui::Vector2f());
                    break;
                case(sf::Keyboard::Key::Right):
                    musicForwardButton->onClick.emit(musicForwardButton.get(), tgui::Vector2f());
                    break;
                }
            }
        }

        if (composition.music.getStatus() != sf::Music::Status::Playing) {
            // Check if music should be playing, but isn't
            if (composition.isMusicPlaying) {
                if (composition.shouldAutoPlay) {
                    composition.autoPlayNext();
                    refreshPlaylistListBox();
                }
                else {
                    composition.stopMusic();
                    composition.loadMusic();
                }
            }
            refreshPlaybackButton();
        }
        refreshProgressSlider();
        refreshTrackInfo();

        window.clear();
        gui.draw();
        window.display();
    }

    return 0;
}

template<typename Ptr>
void applyBorderStyle(const Ptr& widget)
{
    auto r = widget->getRenderer();

    r->setBorders(1);
    r->setBorderColor(tgui::Color::Black);

    if constexpr (requires { r->setBorderColorHover(tgui::Color::Cyan); })
        r->setBorderColorHover(tgui::Color::Cyan);

    if constexpr (requires { r->setBorderColorFocused(tgui::Color::Green); })
        r->setBorderColorFocused(tgui::Color::Green);

    if constexpr (requires { r->setBorderColorDown(tgui::Color::Green); })
        r->setBorderColorDown(tgui::Color::Green);                  // будет вызвано только там, где поддерживается
}

void applyCheckBoxStyle(const tgui::CheckBox::Ptr& cb)
{
    const tgui::Color altCyan(0, 206, 209);

    auto r = cb->getRenderer();

    r->setBorders(1);
    r->setBorderColor(tgui::Color(90, 90, 90));   // обычное состояние
    r->setBorderColorHover(tgui::Color::Cyan);    // наведение
    r->setBorderColorFocused(altCyan); // фокус

    r->setCheckColor(tgui::Color::Cyan);
    r->setCheckColorHover(altCyan);

    auto updateTextColor = [cb]()
        {
            const bool checked = cb->isChecked();
            auto renderer = cb->getRenderer();

            renderer->setTextColor(
                checked ? tgui::Color::Cyan      // выбран
                : tgui::Color(220, 220, 220));   // не выбран

            renderer->setTextColorHover(
                checked ? tgui::Color(0, 206, 209)   // выбран + наведение
                : tgui::Color::White);               // не выбран + наведение
        };

    updateTextColor();

    cb->onChange([updateTextColor](bool)
        {
            updateTextColor();
        });
}
