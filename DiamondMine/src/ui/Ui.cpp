#include "Ui.h"
#include "Dialog.h"
#include "Menu.h"
#include "Shop.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/Sounds.h"
#include "../map/Map.h"
#include "../sprites/ui.h"
#include "../sprites/icons.h"

uint8_t cursorX = 6;
uint8_t cursorY = 3;
uint8_t selectedHotbarPosition = 0;

// The machines in the hotbar, left to right; a slot shows once its machine is unlocked.
static const uint8_t HOTBAR[] = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_SPLITTER, ENTITY_CRUSHER};
#define HOTBAR_SLOTS (sizeof(HOTBAR) / sizeof(HOTBAR[0]))
#define HOTBAR_POSITION_DYNAMITE 5 // a slot of its own once the shop sells dynamite
#define HOTBAR_POSITION_DEMOLISH 6

#define BLAST_FRAMES 24
static uint8_t blastX, blastY, blastFrames = 0; // the explosion being drawn, frames left

// entity to icon mapping
static const uint8_t *const entityIcons[ENTITY_TYPE_COUNT] = {
    nullptr,
    SPR_CONVEYOR,
    SPR_DRILL,
    SPR_SMELTER,
    nullptr, // ENTITY_RAMP: never in the hotbar
    SPR_CRUSHER,
    SPR_SPLITTER};
static_assert(HOTBAR_SLOTS <= HOTBAR_POSITION_DYNAMITE, "the machines' slots end before the dynamite's");

static void highlightCell(int x, int cellY) {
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

static void drawSlot(int x, int y, const uint8_t *icon, const char *text, const bool selected) {
    gfx_roundRect(x, y, 16, 16, 1, selected ? C_RUST : C_SLATE);
    if (icon != nullptr) {
        gfx_blit(icon, x + 2, y + 2, 8, 8, SPRITE_TRANSPARENT);
    }
    if (text != nullptr) {
        gfx_text(x + 15 - gfx_textWidth(text), y + 14, text, C_WHITE);
    }
}

static void drawHotbar() {
    gfx_fillRect(0, 98, 128, 18, C_GREY); // background

    for (uint8_t i = 0; i < HOTBAR_SLOTS; i++) {
        uint8_t type = HOTBAR[i];
        if (!entityUnlocked(type)) {
            drawSlot(1 + i * 18, 99, nullptr, nullptr, false);
            continue;
        }
        char count[6];
        fmtInt(count, stock[type]);
        drawSlot(1 + i * 18, 99, entityIcons[type], count, selectedHotbarPosition == i);
    }

    if (dynamiteUnlocked()) {
        char count[6];
        fmtInt(count, dynamite);
        drawSlot(1 + HOTBAR_POSITION_DYNAMITE * 18, 99, SPR_DYNAMITE, count, selectedHotbarPosition == HOTBAR_POSITION_DYNAMITE);
    }

    drawSlot(111, 99, SPR_DEMOLISH, "REM", selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH);
}

// A flash and a ring of fire growing out of the cell blown up.
static void drawBlast() {
    if (blastFrames == 0) {
        return;
    }
    blastFrames -= 2; // drawn every other frame
    int t = BLAST_FRAMES - blastFrames; // 1 .. BLAST_FRAMES
    int cx = blastX * GRID_SIZE + GRID_SIZE / 2, cy = mapScreenY(blastY) + GRID_SIZE / 2;
    gfx_setClip(0, 0, MAP_TILES_WIDTH * GRID_SIZE, MAP_TILES_HEIGHT_MAX_VISIBLE * GRID_SIZE);
    if (t < 6) {
        gfx_fillCircle(cx, cy, 2 + t * 2, C_WHITE);
    }
    gfx_circle(cx, cy, 3 + t, C_GOLD);
    gfx_circle(cx, cy, 2 + t / 2, C_RED);
    gfx_resetClip();
}

// A black box with a frame, stuck to an edge of the screen (or the hotbar): only the corner pointing
// away from the edges is round. It is drawn as a bigger rounded box whose other corners lie past the
// edges, cut off by the clip. Visible: x0..x1, y0..y1, the frame included.
#define PANEL_R 2
static void drawPanel(int x0, int y0, int x1, int y1, bool left, bool top) {
    gfx_setClip(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
    int bx0 = left ? x0 - PANEL_R - 1 : x0, bx1 = left ? x1 : x1 + PANEL_R + 1;
    int by0 = top ? y0 - PANEL_R - 1 : y0, by1 = top ? y1 : y1 + PANEL_R + 1;
    gfx_fillRoundRect(bx0, by0, bx1 - bx0 + 1, by1 - by0 + 1, PANEL_R, C_BLACK);
    gfx_roundRect(bx0, by0, bx1 - bx0 + 1, by1 - by0 + 1, PANEL_R, C_STONE);
    gfx_resetClip();
}

// Money on the left, the contract on the right, stuck to the top of the screen.
static void drawHud() {
    char buf[24];
    fmtCash(buf, money);
    int w = gfx_textWidth(buf);
    drawPanel(0, 0, w + 3, 8, true, true); // round at the bottom right
    gfx_text(2, 6, buf, C_GOLD);

    if (contractActive()) {
        char *p = fmtStr(buf, itemName(contractItem()));
        p = fmtStr(p, " ");
        p = fmtInt(p, contractDelivered());
        p = fmtStr(p, "/");
        fmtInt(p, contractAmount());
        w = gfx_textWidth(buf);
        drawPanel(126 - w - 3, 0, 127, 8, false, true); // round at the bottom left
        gfx_text(126 - w, 6, buf, C_WHITE);
    }
}

// What is under the cursor, in a box on the hotbar: the machine and the ground it stands on.
// It sits on the half of the screen away from the cursor, so it never hides the cell it names.
static void drawInfo() {
    char buf[32];
    uint8_t tile = getTileAt(cursorX, cursorY);
    const Entity *e = getEntityAt(cursorX, cursorY);
    if (e && e->type == ENTITY_RAMP) {
        fmtStr(buf, "Ramp: sells all it gets");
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
static uint8_t updateCursor() {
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
        return; // only belts are laid in lines (and dynamite goes one stick at a time)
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

// Next unlocked machine, then the demolish slot, then round again.
static bool hotbarPositionUsable(uint8_t pos) {
    if (pos < HOTBAR_SLOTS) {
        return entityUnlocked(HOTBAR[pos]);
    }
    if (pos == HOTBAR_POSITION_DYNAMITE) {
        return dynamiteUnlocked();
    }
    return pos == HOTBAR_POSITION_DEMOLISH;
}

static void nextEntity() {
    do {
        selectedHotbarPosition = selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH ? 0 : selectedHotbarPosition + 1;
    } while (!hotbarPositionUsable(selectedHotbarPosition));
}

// START: a press opens the shop (once it is open for business), held it opens the menu. CHGame leaves
// for the console's menu at 3 s, so ours comes well before.
#define MENU_HOLD_FRAMES 30      // 0.5 s
static uint8_t startHeld = 0xFF; // frames START has been held since it was pressed here; 0xFF = not ours

static void updateStart() {
    if (chgame.justPressed(START_BUTTON)) {
        startHeld = 0;
    }
    if (startHeld == 0xFF) {
        return; // held from the shop or the menu that it closed
    }
    if (chgame.pressed(START_BUTTON)) {
        if (++startHeld >= MENU_HOLD_FRAMES) {
            startHeld = 0xFF;
            openMenu();
        }
    } else {
        startHeld = 0xFF; // let go early: a press
        if (shopUnlocked) {
            openShop();
        }
    }
}

static void updateSelectedEntity() {
    if (chgame.justPressed(BTN_DO)) {
        dragging = true; // until it is let go
        if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
            gameDemolish(cursorX, cursorY);
        } else if (selectedHotbarPosition == HOTBAR_POSITION_DYNAMITE) {
            if (gameBlast(cursorX, cursorY)) {
                blastX = cursorX;
                blastY = cursorY;
                blastFrames = BLAST_FRAMES;
            }
        } else {
            gameBuild(cursorX, cursorY, HOTBAR[selectedHotbarPosition]);
        }
        return;
    }

    if (chgame.justPressed(BTN_TURN)) {
        if (const Entity *e = getEntityAt(cursorX, cursorY)) {
            if (e->actionName) { // not a ramp
                sfx(Sfx::Rotate);
            }
            actionEntity(entitiesMap[cursorX][cursorY]);
            gameDirty = true; // turned
            return;
        }
    }
    if (chgame.justPressed(SELECT_BUTTON)) {
        nextEntity();
        sfx(Sfx::Pick);
    }
}

inline void drawBar() {
    gfx_fillRect(0, 116, 128, 12, C_STONE); // background

    gfx_blit(SPR_BTN_PRIMARY, 0, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
        gfx_text(17, 124, "Remove", C_WHITE);
    } else if (selectedHotbarPosition == HOTBAR_POSITION_DYNAMITE) {
        gfx_text(17, 124, "Blast", C_WHITE);
    } else {
        gfx_text(17, 124, "Place", C_WHITE);
    }

    Entity *e = getEntityAt(cursorX, cursorY);
    if (e && e->actionName) {
        gfx_blit(SPR_BTN_SECONDARY, 44, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
        gfx_text(61, 124, e->actionName, C_WHITE);
    }

    if (shopUnlocked) {
        gfx_blit(SPR_BUTTON_START, 96, 117, SPR_BUTTON_START_W, SPR_BUTTON_START_H, SPRITE_TRANSPARENT);
        gfx_text(112, 124, "Shop", C_WHITE);
    } else {
        gfx_blit(SPR_BUTTON_SELECT, 96, 117, SPR_BUTTON_SELECT_W, SPR_BUTTON_SELECT_H, SPRITE_TRANSPARENT);
        gfx_text(112, 124, "Pick", C_WHITE);
    }
}

void initUi() {
    selectedHotbarPosition = 0; // Start with conveyor selected
    cursorX = 6;                // over the first coal, below a ramp
    cursorY = 3;
}

void updateUi() {
    if (dialogActive()) {
        dragging = false;
        updateDialog();
        return;
    }
    if (menuOpen()) {
        dragging = false;
        updateMenu();
        return;
    }
    if (shopOpen()) {
        dragging = false;
        updateShop();
        return;
    }
    updateStart();
    if (menuOpen() || shopOpen()) {
        return;
    }
    if (dragging && !chgame.pressed(BTN_DO)) {
        dragging = false;
    }
    int fromX = cursorX, fromY = cursorY;
    uint8_t moved = updateCursor();
    if (dragging && moved != 0xFF) {
        dragStep(fromX, fromY, moved);
        return;
    }
    updateSelectedEntity();
}

// The mine keeps working while the shop is open; a message or the menu stops it.
bool uiPaused() {
    return dialogActive() || menuOpen();
}

void drawUi() {
    if (shopOpen()) {
        drawShop();
        drawDialog();
        return;
    }
    drawBlast();
    highlightCell(cursorX, cursorY);
    drawHud();
    drawToast();
    drawInfo();
    drawBar();
    drawHotbar();
    drawMenu();
    drawDialog();
}
