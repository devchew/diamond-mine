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
void updateUi(); // reads buttons: cursor, placing / removing entities, entity choice; or the open dialog / menu / summary
bool uiPaused(); // a dialog or the menu is open: the game waits
#define FAST_STEPS 4
uint8_t uiSpeed(); // how many steps the run takes this frame: more while a button is held
void drawUi();   // drawn last, over the map and entities: cursor, HUD, bottom bar, dialog, menu; or the summary
