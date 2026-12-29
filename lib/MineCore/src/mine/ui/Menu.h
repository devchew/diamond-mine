#pragma once
#include <stdint.h>

// The menu (hold START): a short list of the game's own actions and the settings all games share.

struct MenuItem {
    const char *name;
    bool (*isOn)();  // a setting: shows On or Off, and the menu stays open; nullptr = an action, which closes it
    void (*pick)();
    bool confirm;    // asks to press again
};

// The game defines its menu, MENU_SETTINGS among its own actions. Six rows fit above the hotbar.
extern const MenuItem MENU[];
extern const uint8_t menuRows;
#define MENU_SETTINGS                                    \
    {"Alt mode", settingAltMode, toggleAltMode, false},  \
        {"Swap A/B", settingSwapAB, toggleSwapAB, false}, \
        {"Sound", soundOn, toggleSound, false},          \
        {"Music", musicOn, toggleMusic, false}
bool settingAltMode();
void toggleAltMode();
bool settingSwapAB();
void toggleSwapAB();
bool soundOn();
void toggleSound();
bool musicOn();
void toggleMusic();

bool menuOpen();
void openMenu();
void updateMenu(); // while it is open, instead of the cursor
void drawMenu();
