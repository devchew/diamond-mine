#include "Ui.h"
#include <mine/entities/Entity.h>
#include <mine/game/Items.h>
#include <mine/game/Sounds.h>
#include <mine/map/Map.h>
#include <mine/sprites/icons.h>
#include <mine/sprites/ui.h>
#include <mine/ui/Builder.h>
#include <mine/ui/Dialog.h>
#include <mine/ui/Menu.h>
#include "../game/Game.h"
#include "MineList.h"
#include "Summary.h"

static bool slotUsable(uint8_t position) {
    return position != HOTBAR_POSITION_TOOL; // there is none
}

// The machines with their prices, then REM.
static void drawHotbar() {
    gfx_fillRect(0, 98, 128, 18, C_GREY); // background

    for (uint8_t i = 0; i < HOTBAR_SLOTS; i++) {
        char price[6];
        fmtInt(price, entityPrice(HOTBAR[i]));
        drawSlot(i, entityIcon(HOTBAR[i]), price);
    }
    drawSlot(HOTBAR_POSITION_DEMOLISH, SPR_DEMOLISH, "REM");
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

inline void drawBar() {
    gfx_fillRect(0, 116, 128, 12, C_STONE); // background

    bool running = phase == Phase::Run;
    gfx_blit(SPR_BTN_PRIMARY, 0, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    gfx_text(17, 124, running ? "Hold: faster" : watching ? "Edit" : selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH ? "Remove"
                                                                                                    : "Place",
             C_WHITE);

    Entity *e = getEntityAt(cursorX, cursorY);
    if (!running && (watching || (e && entityCanRotate(*e)))) {
        gfx_blit(SPR_BTN_SECONDARY, 44, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
        gfx_text(61, 124, watching ? "Back" : "Rotate", C_WHITE);
    }

    gfx_blit(SPR_BUTTON_START, 96, 117, SPR_BUTTON_START_W, SPR_BUTTON_START_H, SPRITE_TRANSPARENT);
    gfx_text(112, 124, running ? "Stop" : "Run", C_WHITE);
}

void initUi() {
    initBuilder(6, LOADING_BAY_ROWS); // below a ramp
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
    if (phase == Phase::Done) {
        stopDragging();
        updateSummary();
        return;
    }
    if (watching && phase == Phase::Design && updateWatch()) {
        return;
    }
    // START: a press runs the mine, or stops it; held, it opens the menu.
    StartButton start = readStart();
    if (start == StartButton::Hold && !watching) {
        openMenu();
        return;
    }
    if (start == StartButton::Press) {
        if (phase == Phase::Run) {
            gameStop();
            sfx(Sfx::Close);
        } else {
            gameStart();
        }
    }
    if (phase == Phase::Run || watching) {
        stopDragging();
        updateCursor(); // to look around; nothing can be changed
        return;
    }
    updateBuilder(slotUsable, nullptr);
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
    drawInfo("Ramp: deliver here");
    drawBar();
    if (watching) {
        drawWatch();
    } else {
        drawHotbar();
    }
    drawMenu();
    drawDialog();
}
