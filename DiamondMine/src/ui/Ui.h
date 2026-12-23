#pragma once
#include <stdint.h>
#include "../../config.h"

// Height of the bottom bar in pixels.
#define UI_BAR_HEIGHT 16

// Cursor position in cells and the entity A places.
extern uint8_t cursorX;
extern uint8_t cursorY;
extern uint8_t selectedHotbarPosition;

void initUi();
void updateUi(); // reads buttons: cursor, placing / removing entities, entity choice; or the open dialog / shop
bool uiPaused(); // a dialog or the shop is open: the game waits
void drawUi();   // drawn last, over the map and entities: cursor, money, bottom bar, dialog, shop
