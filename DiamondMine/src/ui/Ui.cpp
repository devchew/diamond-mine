#include "Ui.h"
#include "Dialog.h"
#include "Shop.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../map/Map.h"
#include "../sprites/ui.h"
#include "../sprites/icons.h"

uint8_t cursorX = 6;
uint8_t cursorY = 3;
uint8_t selectedHotbarPosition = 0;

// The machines in the hotbar, left to right; a slot shows once its machine is unlocked.
static const uint8_t HOTBAR[] = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER};
#define HOTBAR_SLOTS (sizeof(HOTBAR) / sizeof(HOTBAR[0]))
#define HOTBAR_POSITION_DEMOLISH 6

// entity to icon mapping
static const uint8_t *const entityIcons[ENTITY_TYPE_COUNT] = {
    nullptr,
    SPR_CONVEYOR,
    SPR_DRILL,
    SPR_CRUSHER, // ENTITY_SMELTER: no icon of its own yet
    nullptr};    // ENTITY_RAMP: never in the hotbar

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

    drawSlot(111, 99, SPR_DEMOLISH, "REM", selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH);
}

// Money on the left, the contract on the right, over the top of the map.
static void drawHud() {
    char buf[24];
    fmtCash(buf, money);
    int w = gfx_textWidth(buf);
    gfx_fillRect(0, 0, w + 4, 8, C_BLACK);
    gfx_text(2, 6, buf, C_GOLD);

    if (contractActive()) {
        char *p = fmtStr(buf, itemName(contractItem()));
        p = fmtStr(p, " ");
        p = fmtInt(p, contractDelivered());
        p = fmtStr(p, "/");
        fmtInt(p, contractAmount());
        w = gfx_textWidth(buf);
        gfx_fillRect(126 - w - 2, 0, w + 4, 8, C_BLACK);
        gfx_text(126 - w, 6, buf, C_WHITE);
    }
}

static void updateCursor() {
    // Update cursor position based on button input; it stays on the land bought so far.
    if (chgame.justPressed(UP_BUTTON)) {
        cursorY = (cursorY > 0) ? cursorY - 1 : currentMapHeight - 1;
    }
    if (chgame.justPressed(DOWN_BUTTON)) {
        cursorY = (cursorY < currentMapHeight - 1) ? cursorY + 1 : 0;
    }
    if (chgame.justPressed(LEFT_BUTTON)) {
        cursorX = (cursorX > 0) ? cursorX - 1 : MAP_TILES_WIDTH - 1;
    }
    if (chgame.justPressed(RIGHT_BUTTON)) {
        cursorX = (cursorX < MAP_TILES_WIDTH - 1) ? cursorX + 1 : 0;
    }
    // The view follows the cursor (also when it wraps from the bottom to the top).
    scrollToRow(cursorY);
}

// Next unlocked machine, then the demolish slot, then round again.
static void nextEntity() {
    do {
        selectedHotbarPosition = selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH ? 0 : selectedHotbarPosition + 1;
        if (selectedHotbarPosition >= HOTBAR_SLOTS) {
            selectedHotbarPosition = HOTBAR_POSITION_DEMOLISH;
        }
    } while (selectedHotbarPosition != HOTBAR_POSITION_DEMOLISH && !entityUnlocked(HOTBAR[selectedHotbarPosition]));
}

static void updateSelectedEntity() {
    if (chgame.justPressed(A_BUTTON)) {
        if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
            gameDemolish(cursorX, cursorY);
        } else {
            gameBuild(cursorX, cursorY, HOTBAR[selectedHotbarPosition]);
        }
        return;
    }

    if (chgame.justPressed(B_BUTTON)) {
        if (getEntityAt(cursorX, cursorY)) {
            actionEntity(entitiesMap[cursorX][cursorY]);
            gameDirty = true; // turned
            return;
        }
    }
    if (chgame.justPressed(SELECT_BUTTON)) {
        nextEntity();
    }
    if (chgame.justPressed(START_BUTTON) && shopUnlocked) {
        openShop();
    }
}

inline void drawBar() {
    gfx_fillRect(0, 116, 128, 12, C_STONE); // background

    gfx_blit(SPR_BUTTON_A, 1, 117, SPR_BUTTON_A_W, SPR_BUTTON_A_H, SPRITE_TRANSPARENT);
    if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
        gfx_text(18, 124, "Remove", C_WHITE);
    } else {
        gfx_text(18, 124, "Place", C_WHITE);
    }

    Entity *e = getEntityAt(cursorX, cursorY);
    if (e && e->actionName) {
        gfx_blit(SPR_BUTTON_B, 42, 117, SPR_BUTTON_B_W, SPR_BUTTON_B_H, SPRITE_TRANSPARENT);
        gfx_text(59, 124, e->actionName, C_WHITE);
    }

    if (shopUnlocked) {
        gfx_text(91, 124, "STA:Shop", C_GOLD);
    } else {
        gfx_blit(SPR_BUTTON_SELECT, 87, 117, SPR_BUTTON_SELECT_W, SPR_BUTTON_SELECT_H, SPRITE_TRANSPARENT);
        gfx_text(105, 124, "Pick", C_WHITE);
    }
}

void initUi() {
    selectedHotbarPosition = 0; // Start with conveyor selected
    cursorX = 6;                // over the first coal, below a ramp
    cursorY = 3;
}

void updateUi() {
    if (dialogActive()) {
        updateDialog();
        return;
    }
    if (shopOpen()) {
        updateShop();
        return;
    }
    updateCursor();
    updateSelectedEntity();
}

bool uiPaused() {
    return dialogActive() || shopOpen();
}

void drawUi() {
    if (shopOpen()) {
        drawShop();
        drawDialog();
        return;
    }
    highlightCell(cursorX, cursorY);
    drawHud();
    drawToast();
    drawBar();
    drawHotbar();
    drawDialog();
}
