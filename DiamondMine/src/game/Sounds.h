#pragma once
#include <chgame/Audio.h>

// The sound effects and jingles, over the music (audio/AtmSynth.h). They play one at a time: one of
// lower priority than the one playing is dropped, any other cuts it off (Sounds.cpp).
enum class Sfx : uint8_t {
    Cursor,
    Pick, // the next machine, a menu option, a message closed
    Place,
    Rotate,
    Remove,
    Deny,
    Open, // the shop or the menu
    Close,
    Buy,
    Message,
    Land,
    Blast,
    Contract, // jingle: a contract done
    Win,      // jingle: the first diamond sold
    COUNT
};

void initSounds(); // before anything plays; sound and music are on until a save says otherwise
void sfx(Sfx s);

void blinkLed(uint8_t blinks); // the status LED, up to 15 times
void updateLed();             // once a frame

bool soundOn();
void setSoundOn(bool on); // all of it, the music too

// The tune in the background (audio/song.h, written by scripts/song.py), on its own switch.
bool musicOn();
void setMusicOn(bool on); // on: from the start
