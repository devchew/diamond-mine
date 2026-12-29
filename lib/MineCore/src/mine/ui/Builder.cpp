#include "Builder.h"
#include "../Hooks.h"
#include "../entities/Entity.h"
#include "../game/Sounds.h"
#include "../map/Map.h"
#include "../sprites/icons.h"

uint8_t cursorX = 6;
uint8_t cursorY = 3;
uint8_t selectedHotbarPosition = 0;

const uint8_t HOTBAR[HOTBAR_SLOTS] = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_SPLITTER, ENTITY_CRUSHER};

const uint8_t *entityIcon(uint8_t entityType) {
    static const uint8_t *const ICONS[ENTITY_TYPE_COUNT] = {
        nullptr,
        SPR_CONVEYOR,
        SPR_DRILL,
        SPR_SMELTER,
        nullptr, // ENTITY_RAMP: never in the hotbar
        SPR_CRUSHER,
        SPR_SPLITTER,
    };
    return ICONS[entityType];
}

void highlightCell(int x, int cellY) {
    // dashed rectangle around the map cell at (x, cellY)
    int y0 = mapScreenY(cellY);
    for (int i = 0; i < GRID_SIZE; i++) {
        if (i % 4 < 2) {
            gfx_pixel(x * GRID_SIZE + i, y0, C_WHITE);                 // top
            gfx_pixel(x * GRID_SIZE + i, y0 + GRID_SIZE - 1, C_WHITE); // bottom
            gfx_pixel(x * GRID_SIZE, y0 + i, C_WHITE);                 // left
            gfx_pixel(x * GRID_SIZE + GRID_SIZE - 1, y0 + i, C_WHITE); // right
        }
    }
}

void drawSlot(uint8_t position, const uint8_t *icon, const char *text) {
    const int x = position == HOTBAR_POSITION_DEMOLISH ? 111 : 1 + position * 18, y = 99;
    const bool selected = icon && position == selectedHotbarPosition;
    gfx_roundRect(x, y, 16, 16, 1, selected ? C_RUST : C_SLATE);
    if (icon != nullptr) {
        gfx_blit(icon, x + 2, y + 2, 8, 8, SPRITE_TRANSPARENT);
    }
    if (text != nullptr) {
        gfx_text(x + 15 - gfx_textWidth(text), y + 14, text, C_WHITE);
    }
}

// A black box with a frame, stuck to an edge of the screen (or the hotbar): only the corner pointing
// away from the edges is round. It is drawn as a bigger rounded box whose other corners lie past the
// edges, cut off by the clip. Visible: x0..x1, y0..y1, the frame included.
#define PANEL_R 2
void drawPanel(int x0, int y0, int x1, int y1, bool left, bool top) {
    gfx_setClip(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
    int bx0 = left ? x0 - PANEL_R - 1 : x0, bx1 = left ? x1 : x1 + PANEL_R + 1;
    int by0 = top ? y0 - PANEL_R - 1 : y0, by1 = top ? y1 : y1 + PANEL_R + 1;
    gfx_fillRoundRect(bx0, by0, bx1 - bx0 + 1, by1 - by0 + 1, PANEL_R, C_BLACK);
    gfx_roundRect(bx0, by0, bx1 - bx0 + 1, by1 - by0 + 1, PANEL_R, C_STONE);
    gfx_resetClip();
}

// What is under the cursor, in a box on the hotbar: the machine and the ground it stands on.
// It sits on the half of the screen away from the cursor, so it never hides the cell it names.
void drawInfo(const char *ramp) {
    char buf[32];
    uint8_t tile = getTileAt(cursorX, cursorY);
    const Entity *e = getEntityAt(cursorX, cursorY);
    if (e && e->type == ENTITY_RAMP) {
        fmtStr(buf, ramp);
    } else if (e) {
        char *p = fmtStr(buf, entityName(e->type));
        if (tile != MAP_EMPTY) {
            p = fmtStr(p, " on ");
            fmtStr(p, mapTileName(tile));
        }
    } else if (tile == MAP_EMPTY) {
        return; // plain earth: nothing worth saying
    } else {
        fmtStr(buf, tile == MAP_STONE ? "Rock" : mapTileName(tile));
    }
    int w = gfx_textWidth(buf);
    if (cursorX < MAP_TILES_WIDTH / 2) {
        drawPanel(126 - w - 3, 89, 127, 97, false, false); // round at the top left
        gfx_text(126 - w, 96, buf, C_WHITE);
    } else {
        drawPanel(0, 89, w + 3, 97, true, false); // round at the top right
        gfx_text(2, 96, buf, C_WHITE);
    }
}

// Hold BTN_DO and move: a line of belts, or (on the REM slot) a line of removals. Starts with it pressed.
static bool dragging = false;

// Holding a direction moves on by itself, faster the longer it is held.
#define REPEAT_DELAY 16 // frames held before the first repeat
static uint8_t heldFrames[4];

static bool directionFires(uint8_t dir, uint8_t button) {
    if (!chgame.pressed(button)) {
        heldFrames[dir] = 0;
        return false;
    }
    uint8_t h = heldFrames[dir] < UINT8_MAX ? ++heldFrames[dir] : UINT8_MAX;
    if (h == 1) {
        return true; // the press itself
    }
    if (h < REPEAT_DELAY) {
        return false;
    }
    uint8_t rate = h < 48 ? 6 : h < 96 ? 4
                                       : 2; // 10, then 15, then 30 cells a second
    return (h - REPEAT_DELAY) % rate == 0;
}

// Moves the cursor one cell for a pressed (or held) direction; returns the direction (0 up .. 3 left)
// or 0xFF. It stops at the edges of the land owned. While dragging it moves one cell a frame, so the
// line stays in one piece.
uint8_t updateCursor() {
    static const uint8_t BUTTONS[4] = {UP_BUTTON, RIGHT_BUTTON, DOWN_BUTTON, LEFT_BUTTON};
    uint8_t moved = 0xFF;
    for (uint8_t dir = 0; dir < 4; dir++) {
        if (!directionFires(dir, BUTTONS[dir]) || (dragging && moved != 0xFF)) {
            continue;
        }
        int x = cursorX + DIR_DX[dir], y = cursorY + DIR_DY[dir];
        if (x < 0 || x >= MAP_TILES_WIDTH || y < 0 || y >= currentMapHeight) {
            continue;
        }
        cursorX = x;
        cursorY = y;
        moved = dir;
    }
    if (moved != 0xFF) {
        sfx(Sfx::Cursor);
    }
    scrollToRow(cursorY); // the view follows the cursor
    return moved;
}

// One step of a drag: the cursor has just moved `dir` from (fromX, fromY) while BTN_DO is held.
static void dragStep(int fromX, int fromY, uint8_t dir) {
    if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
        gameDemolish(cursorX, cursorY);
        return;
    }
    if (selectedHotbarPosition >= HOTBAR_SLOTS || HOTBAR[selectedHotbarPosition] != ENTITY_CONVEYOR) {
        return; // only belts are laid in lines (and the tool works on one cell at a time)
    }
    // A belt on the new cell, pointing on; a belt already there is turned, any other machine is left alone.
    Entity *here = getEntityAt(cursorX, cursorY);
    if (here) {
        if (here->type == ENTITY_CONVEYOR && here->direction != dir) {
            setEntityDirection(*here, dir);
            gameDirty = true;
        }
    } else if (gameBuild(cursorX, cursorY, ENTITY_CONVEYOR)) {
        here = getEntityAt(cursorX, cursorY);
        setEntityDirection(*here, dir);
    }
    // The belt we came from points at the new cell, if what is there takes items from that side:
    // a belt, the back of a smelter, a ramp. Not at a drill, nor at a cell the belt could not go on.
    uint8_t side = (dir + 2) % 4; // the new cell's side facing the old one
    Entity *prev = getEntityAt(fromX, fromY);
    if (here && (here->ioDirection & IO_IN(side)) && prev && prev->type == ENTITY_CONVEYOR && prev->direction != dir) {
        setEntityDirection(*prev, dir);
        gameDirty = true;
    }
}

// The next slot that can be picked, then round again.
static void nextSlot(bool (*usable)(uint8_t)) {
    do {
        selectedHotbarPosition = selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH ? 0 : selectedHotbarPosition + 1;
    } while (!usable(selectedHotbarPosition));
}

// CHGame leaves for the console's menu when START is held for 3 s, so ours comes well before.
#define HOLD_FRAMES 30           // 0.5 s
static uint8_t startHeld = 0xFF; // frames START has been held since it was pressed here; 0xFF = not ours

StartButton readStart() {
    if (chgame.justPressed(START_BUTTON)) {
        startHeld = 0;
    }
    if (startHeld == 0xFF) {
        return StartButton::None; // held from the page or the menu that it closed
    }
    if (!chgame.pressed(START_BUTTON)) {
        startHeld = 0xFF;
        return StartButton::Press;
    }
    if (++startHeld >= HOLD_FRAMES) {
        startHeld = 0xFF;
        return StartButton::Hold;
    }
    return StartButton::None;
}

static void updateSelectedEntity(bool (*usable)(uint8_t), void (*tool)()) {
    if (chgame.justPressed(BTN_DO)) {
        dragging = true; // until it is let go
        if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
            gameDemolish(cursorX, cursorY);
        } else if (selectedHotbarPosition == HOTBAR_POSITION_TOOL) {
            tool();
        } else {
            gameBuild(cursorX, cursorY, HOTBAR[selectedHotbarPosition]);
        }
        return;
    }

    if (chgame.justPressed(BTN_TURN)) {
        if (const Entity *e = getEntityAt(cursorX, cursorY)) {
            if (entityCanRotate(*e)) {
                sfx(Sfx::Rotate);
            }
            actionEntity(entitiesMap[cursorX][cursorY]);
            gameDirty = true; // turned
            return;
        }
    }
    if (chgame.justPressed(SELECT_BUTTON)) {
        nextSlot(usable);
        sfx(Sfx::Pick);
    }
}

void initBuilder(uint8_t x, uint8_t y) {
    selectedHotbarPosition = 0;
    cursorX = x;
    cursorY = y;
    dragging = false;
    startHeld = 0xFF;
}

void stopDragging() {
    dragging = false;
}

void updateBuilder(bool (*usable)(uint8_t), void (*tool)()) {
    if (dragging && !chgame.pressed(BTN_DO)) {
        dragging = false;
    }
    int fromX = cursorX, fromY = cursorY;
    uint8_t moved = updateCursor();
    if (dragging && moved != 0xFF) {
        dragStep(fromX, fromY, moved);
        return;
    }
    updateSelectedEntity(usable, tool);
}
