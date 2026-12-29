#include "Ui.h"
#include <mine/entities/Entity.h>
#include <mine/game/Sounds.h>
#include <mine/sprites/icons.h>
#include <mine/sprites/ui.h>
#include <mine/ui/Builder.h>
#include <mine/ui/Dialog.h>
#include <mine/ui/Menu.h>
#include "../game/Game.h"
#include "../map/Plot.h"
#include "Shop.h"

#define BLAST_FRAMES 24
static uint8_t blastX, blastY, blastFrames = 0; // the explosion being drawn, frames left

// A machine shows once it is unlocked, dynamite once the shop sells it.
static bool slotUsable(uint8_t position) {
    if (position < HOTBAR_SLOTS) {
        return entityUnlocked(HOTBAR[position]);
    }
    return position != HOTBAR_POSITION_TOOL || dynamiteUnlocked();
}

static void useDynamite() {
    if (gameBlast(cursorX, cursorY)) {
        blastX = cursorX;
        blastY = cursorY;
        blastFrames = BLAST_FRAMES;
    }
}

// The machines with how many are in stock, dynamite, then REM.
static void drawHotbar() {
    gfx_fillRect(0, 98, 128, 18, C_GREY); // background

    char count[6];
    for (uint8_t i = 0; i < HOTBAR_SLOTS; i++) {
        fmtInt(count, stock[HOTBAR[i]]);
        bool usable = slotUsable(i);
        drawSlot(i, usable ? entityIcon(HOTBAR[i]) : nullptr, usable ? count : nullptr);
    }
    if (dynamiteUnlocked()) {
        fmtInt(count, dynamite);
        drawSlot(HOTBAR_POSITION_TOOL, SPR_DYNAMITE, count);
    }
    drawSlot(HOTBAR_POSITION_DEMOLISH, SPR_DEMOLISH, "REM");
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

inline void drawBar() {
    gfx_fillRect(0, 116, 128, 12, C_STONE); // background

    gfx_blit(SPR_BTN_PRIMARY, 0, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
        gfx_text(17, 124, "Remove", C_WHITE);
    } else if (selectedHotbarPosition == HOTBAR_POSITION_TOOL) {
        gfx_text(17, 124, "Blast", C_WHITE);
    } else {
        gfx_text(17, 124, "Place", C_WHITE);
    }

    Entity *e = getEntityAt(cursorX, cursorY);
    if (e && entityCanRotate(*e)) {
        gfx_blit(SPR_BTN_SECONDARY, 44, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
        gfx_text(61, 124, "Rotate", C_WHITE);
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
    initBuilder(6, 3); // over the first coal, below a ramp
}

void updateUi() {
    if (dialogActive()) {
        stopDragging();
        updateDialog();
        return;
    }
    if (menuOpen()) {
        stopDragging();
        updateMenu();
        return;
    }
    if (shopOpen()) {
        stopDragging();
        updateShop();
        return;
    }
    // START: a press opens the shop (once it is open for business), held it opens the menu.
    StartButton start = readStart();
    if (start == StartButton::Hold) {
        openMenu();
        return;
    }
    if (start == StartButton::Press && shopUnlocked) {
        openShop();
        return;
    }
    updateBuilder(slotUsable, useDynamite);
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
    drawInfo("Ramp: sells all it gets");
    drawBar();
    drawHotbar();
    drawMenu();
    drawDialog();
}
