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
void updateUi(); // reads buttons: cursor, placing / removing entities, entity choice
void drawUi();   // drawn last, over the map and entities: cursor and bottom bar
