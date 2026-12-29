#include "Menu.h"
#include "Widgets.h"
#include "../config.h"
#include "../game/Sounds.h"
#include "../sprites/ui.h"


#define MENU_X 14
#define MENU_W 100
#define MENU_Y 10
#define MENU_ROW_H 13
#define MENU_TOP (MENU_Y + 14) // the first row, under the title

static bool open = false;
static uint8_t row = 0;
static bool confirming = false; // an item with `confirm` picked once: the next time does it

bool settingAltMode() {
    return altMode;
}
void toggleAltMode() {
    altMode = !altMode;
}
bool settingSwapAB() {
    return swapAB;
}
void toggleSwapAB() {
    swapAB = !swapAB;
}
void toggleSound() {
    setSoundOn(!soundOn());
}
void toggleMusic() {
    setMusicOn(!musicOn());
}

bool menuOpen() {
    return open;
}

void openMenu() {
    open = true;
    sfx(Sfx::Open);
    row = 0;
    confirming = false;
}

void updateMenu() {
    if (chgame.justPressed(BTN_TURN) || chgame.justPressed(START_BUTTON)) {
        open = false;
        sfx(Sfx::Close);
        return;
    }
    if (chgame.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        confirming = false;
        sfx(Sfx::Cursor);
    }
    if (chgame.justPressed(UP_BUTTON) && row > 0) {
        row--;
    }
    if (chgame.justPressed(DOWN_BUTTON) && row < menuRows - 1) {
        row++;
    }
    if (!chgame.justPressed(BTN_DO)) {
        return;
    }
    const MenuItem &item = MENU[row];
    if (item.confirm && !confirming) {
        confirming = true;
    } else {
        if (item.isOn) {
            gameDirty = true; // a setting: kept in the save
        } else {
            open = false;
        }
        item.pick();
    }
    sfx(Sfx::Pick); // last: heard when the sound has just come on
}

void drawMenu() {
    if (!open) {
        return;
    }
    int h = MENU_TOP - MENU_Y + menuRows * MENU_ROW_H + 12;
    gfx_fillRoundRect(MENU_X, MENU_Y, MENU_W, h, 3, C_DARK_BLUE);
    gfx_roundRect(MENU_X, MENU_Y, MENU_W, h, 3, C_GOLD);
    gfx_fillRect(MENU_X + 1, MENU_Y + 1, MENU_W - 2, 10, C_DARK_EARTH);
    bigText(MENU_X + 4, MENU_Y + 2, "Menu", C_GOLD);

    for (uint8_t r = 0; r < menuRows; r++) {
        int y = MENU_TOP + r * MENU_ROW_H;
        bool selected = r == row;
        gfx_fillRoundRect(MENU_X + 3, y, MENU_W - 6, MENU_ROW_H - 2, 2, selected ? C_SLATE : C_DARK_BLUE);
        if (selected) {
            gfx_roundRect(MENU_X + 3, y, MENU_W - 6, MENU_ROW_H - 2, 2, C_GOLD);
        }
        const MenuItem &item = MENU[r];
        bool confirm = selected && confirming;
        const char *name = !confirm ? item.name : swapAB ? "Sure? A again"
                                                         : "Sure? B again";
        bigText(MENU_X + 7, y + 2, name, confirm ? C_RED : C_WHITE);
        if (item.isOn) {
            bool on = item.isOn();
            bigText(MENU_X + MENU_W - 25, y + 2, on ? "On" : "Off", on ? C_GREEN : C_STONE);
        }
    }

    int fy = MENU_Y + h - 11;
    gfx_blit(SPR_BTN_PRIMARY, MENU_X + 4, fy, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    gfx_text(MENU_X + 21, fy + 7, "OK", C_WHITE);
    gfx_blit(SPR_BTN_SECONDARY, MENU_X + 50, fy, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    gfx_text(MENU_X + 67, fy + 7, "Close", C_WHITE);
}
