#pragma once
#include <stdint.h>

// The menu: START held opens it over the game, BTN_TURN (A) or START closes it, BTN_DO (B) picks. Save the game,
// alt mode on / off, swap A/B, a new game (BTN_DO twice). The game waits while it is open.
bool menuOpen();
void openMenu();
void updateMenu(); // reads buttons while menuOpen()
void drawMenu();
