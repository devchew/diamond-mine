#pragma once
#include <stdint.h>
#include "../config.h"

// Building with the cursor and the hotbar: what every game does the same. The game draws its own hotbar and HUD
// with the pieces below, and decides in gameBuild / gameDemolish (Hooks.h) what may be done.

// Cursor position in cells, and the slot of the hotbar that is picked.
extern uint8_t cursorX;
extern uint8_t cursorY;
extern uint8_t selectedHotbarPosition;

// The hotbar, left to right: the machines, a tool of the game's own (or nothing), demolish.
#define HOTBAR_SLOTS 5
extern const uint8_t HOTBAR[HOTBAR_SLOTS];
#define HOTBAR_POSITION_TOOL 5
#define HOTBAR_POSITION_DEMOLISH 6

void initBuilder(uint8_t x, uint8_t y); // the cursor there, the first machine picked, nothing held
// Something else takes the buttons (a message, the menu): lets go of the line being laid.
void stopDragging();

// START, once a frame: Press when it is let go early, Hold once it has been held long enough.
enum class StartButton : uint8_t {
    None,
    Press,
    Hold,
};
StartButton readStart();

// Moves the cursor, and the view with it. Returns the direction (0 up .. 3 left), 0xFF if it stayed.
uint8_t updateCursor();
// The cursor, building, removing, turning, picking from the hotbar. `usable`: whether a slot can be picked;
// `tool`: BTN_DO on HOTBAR_POSITION_TOOL.
void updateBuilder(bool (*usable)(uint8_t position), void (*tool)());

void highlightCell(int x, int cellY);
// A slot of the hotbar at its place; `icon` nullptr = an empty one.
void drawSlot(uint8_t position, const uint8_t *icon, const char *text);
const uint8_t *entityIcon(uint8_t entityType);
// A black box with a frame, stuck to an edge of the screen (or the hotbar): only the corner pointing away from
// the edges is round. Visible: x0..x1, y0..y1, the frame included.
void drawPanel(int x0, int y0, int x1, int y1, bool left, bool top);
// What is under the cursor, in a box on the hotbar. `ramp`: what to say on a ramp.
void drawInfo(const char *ramp);
