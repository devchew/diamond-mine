#pragma once
#include <stdint.h>

// The mines saved on the SD card for a challenge, over the whole screen; then one of them on the plot (`watching`).
void openMineList(uint8_t challenge); // from the list of challenges, which stays open under it
bool mineListOpen();
void updateMineList();
void drawMineList();

// While watching and not running: B edits the mine, A goes back to the list. true if a button was taken.
bool updateWatch();
// In place of the hotbar.
void drawWatch();
