#include "Ui.h"
#include "Dialog.h"
#include "Menu.h"
#include "Summary.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/Items.h"
#include "../game/Sounds.h"
#include "../map/Map.h"
#include "../sprites/ui.h"
#include "../sprites/icons.h"

uint8_t cursorX = 6;
uint8_t cursorY = LOADING_BAY_ROWS;
uint8_t selectedHotbarPosition = 0;

// The machines in the hotbar, left to right.
static const uint8_t HOTBAR[] = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_SPLITTER, ENTITY_CRUSHER};
#define HOTBAR_SLOTS (sizeof(HOTBAR) / sizeof(HOTBAR[0]))
#define HOTBAR_POSITION_DEMOLISH HOTBAR_SLOTS

// entity to icon mapping
static const uint8_t *const entityIcons[ENTITY_TYPE_COUNT] = {
    nullptr,
    SPR_CONVEYOR,
    SPR_DRILL,
    SPR_SMELTER,
    nullptr, // ENTITY_RAMP: never in the hotbar
    SPR_CRUSHER,
    SPR_SPLITTER};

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

// The machines with their prices, then REM.
static void drawHotbar() {
    gfx_fillRect(0, 98, 128, 18, C_GREY); // background

    for (uint8_t i = 0; i < HOTBAR_SLOTS; i++) {
        uint8_t type = HOTBAR[i];
        char price[6];
        fmtInt(price, entityPrice(type));
        drawSlot(1 + i * 18, 99, entityIcons[type], price, selectedHotbarPosition == i);
    }

    drawSlot(111, 99, SPR_DEMOLISH, "REM", selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH);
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

// The cost of the machines on the left, the time in the middle, the goal on the right, stuck to the top of
// the screen.
static void drawHud() {
    char buf[24];
    fmtMoney(buf, gameCost());
    int w = gfx_textWidth(buf);
    drawPanel(0, 0, w + 3, 8, true, true); // round at the bottom right
    gfx_text(2, 6, buf, C_GOLD);

    char *p = buf;
    if (phase == Phase::Run) {
        fmtTenths(buf, gameTime());
        gfx_fillRect(48, 0, 31, 8, C_BLACK);
        gfx_text(51, 6, buf, C_WHITE);
        p = fmtInt(p, gameDelivered());
        p = fmtStr(p, "/");
    }
    fmtInt(p, challenge().amount);
    w = gfx_textWidth(buf) + ITEM_W + 2;
    drawPanel(126 - w - 3, 0, 127, 9, false, true); // round at the bottom left
    gfx_fillRect(126 - w - 1, 0, ITEM_W + 2, 9, C_EARTH); // coal does not show on black
    gfx_blit(SPR_ITEMS[challenge().item], 126 - w, 0, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
    gfx_text(126 - w + ITEM_W + 2, 6, buf, C_WHITE);
}

// What is under the cursor, in a box on the hotbar: the machine and the ground it stands on.
// It sits on the half of the screen away from the cursor, so it never hides the cell it names.
static void drawInfo() {
    char buf[32];
    uint8_t tile = getTileAt(cursorX, cursorY);
    const Entity *e = getEntityAt(cursorX, cursorY);
    if (e && e->type == ENTITY_RAMP) {
        fmtStr(buf, "Ramp: deliver here");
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
// or 0xFF. It stops at the edges of the plot. While dragging it moves one cell a frame, so the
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
        return; // only belts are laid in lines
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

// Next machine, then the demolish slot, then round again.
static void nextEntity() {
    selectedHotbarPosition = selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH ? 0 : selectedHotbarPosition + 1;
}

// START: a press runs the mine, or stops it; held, it opens the menu. CHGame leaves
// for the console's menu at 3 s, so ours comes well before.
#define MENU_HOLD_FRAMES 30      // 0.5 s
static uint8_t startHeld = 0xFF; // frames START has been held since it was pressed here; 0xFF = not ours

static void updateStart() {
    if (chgame.justPressed(START_BUTTON)) {
        startHeld = 0;
    }
    if (startHeld == 0xFF) {
        return; // held from the menu that it closed
    }
    if (chgame.pressed(START_BUTTON)) {
        if (++startHeld >= MENU_HOLD_FRAMES) {
            startHeld = 0xFF;
            openMenu();
        }
    } else {
        startHeld = 0xFF; // let go early: a press
        if (phase == Phase::Run) {
            gameStop();
            sfx(Sfx::Close);
        } else {
            gameStart();
        }
    }
}

static void updateSelectedEntity() {
    if (chgame.justPressed(BTN_DO)) {
        dragging = true; // until it is let go
        if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
            gameDemolish(cursorX, cursorY);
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
        nextEntity();
        sfx(Sfx::Pick);
    }
}

inline void drawBar() {
    gfx_fillRect(0, 116, 128, 12, C_STONE); // background

    bool running = phase == Phase::Run;
    gfx_blit(SPR_BTN_PRIMARY, 0, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    gfx_text(17, 124, running ? "Hold: faster" : selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH ? "Remove"
                                                                                                    : "Place",
             C_WHITE);

    Entity *e = getEntityAt(cursorX, cursorY);
    if (!running && e && entityCanRotate(*e)) {
        gfx_blit(SPR_BTN_SECONDARY, 44, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
        gfx_text(61, 124, "Rotate", C_WHITE);
    }

    gfx_blit(SPR_BUTTON_START, 96, 117, SPR_BUTTON_START_W, SPR_BUTTON_START_H, SPRITE_TRANSPARENT);
    gfx_text(112, 124, running ? "Stop" : "Run", C_WHITE);
}

void initUi() {
    selectedHotbarPosition = 0; // Start with conveyor selected
    cursorX = 6;                // below a ramp
    cursorY = LOADING_BAY_ROWS;
    dragging = false;
    startHeld = 0xFF;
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
    if (phase == Phase::Done) {
        dragging = false;
        updateSummary();
        return;
    }
    updateStart();
    if (menuOpen()) {
        return;
    }
    if (phase == Phase::Run) {
        dragging = false;
        updateCursor(); // to look around; nothing can be changed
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

bool uiPaused() {
    return dialogActive() || menuOpen();
}

uint8_t uiSpeed() {
    return chgame.pressed(BTN_DO) || chgame.pressed(BTN_TURN) ? FAST_STEPS : 1;
}

void drawUi() {
    if (phase == Phase::Done) {
        drawSummary();
        return;
    }
    if (phase == Phase::Design) {
        highlightCell(cursorX, cursorY);
    }
    drawHud();
    drawToast();
    drawInfo();
    drawBar();
    drawHotbar();
    drawMenu();
    drawDialog();
}
