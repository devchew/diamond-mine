#include "Menu.h"
#include "ChallengeList.h"
#include "Widgets.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/Sounds.h"
#include "../sprites/ui.h"

#define MENU_CHALLENGES 0
#define MENU_CLEAR 1
#define MENU_ALT 2
#define MENU_SWAP 3
#define MENU_SOUND 4
#define MENU_MUSIC 5
#define MENU_ROWS 6

#define MENU_X 14
#define MENU_W 100
#define MENU_Y 10
#define MENU_ROW_H 13
#define MENU_TOP (MENU_Y + 14) // the first row, under the title

static bool open = false;
static uint8_t row = 0;
static bool confirmClear = false; // picked once: the next time takes every machine down

bool menuOpen() {
    return open;
}

void openMenu() {
    open = true;
    sfx(Sfx::Open);
    row = 0;
    confirmClear = false;
}

void updateMenu() {
    if (chgame.justPressed(BTN_TURN) || chgame.justPressed(START_BUTTON)) {
        open = false;
        sfx(Sfx::Close);
        return;
    }
    if (chgame.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        confirmClear = false;
        sfx(Sfx::Cursor);
    }
    if (chgame.justPressed(UP_BUTTON) && row > 0) {
        row--;
    }
    if (chgame.justPressed(DOWN_BUTTON) && row < MENU_ROWS - 1) {
        row++;
    }
    if (!chgame.justPressed(BTN_DO)) {
        return;
    }
    if (row == MENU_CHALLENGES) {
        open = false;
        openChallengeList();
    } else if (row == MENU_ALT || row == MENU_SWAP) {
        bool &on = row == MENU_ALT ? altMode : swapAB;
        on = !on;
        gameDirty = true; // kept in the save
    } else if (row == MENU_SOUND) {
        setSoundOn(!soundOn());
        gameDirty = true;
    } else if (row == MENU_MUSIC) {
        setMusicOn(!musicOn());
        gameDirty = true;
    } else if (confirmClear) {
        open = false;
        gameClear();
    } else {
        confirmClear = true;
    }
    sfx(Sfx::Pick); // last: heard when the sound has just come on
}

void drawMenu() {
    if (!open) {
        return;
    }
    int h = MENU_TOP - MENU_Y + MENU_ROWS * MENU_ROW_H + 12;
    gfx_fillRoundRect(MENU_X, MENU_Y, MENU_W, h, 3, C_DARK_BLUE);
    gfx_roundRect(MENU_X, MENU_Y, MENU_W, h, 3, C_GOLD);
    gfx_fillRect(MENU_X + 1, MENU_Y + 1, MENU_W - 2, 10, C_DARK_EARTH);
    bigText(MENU_X + 4, MENU_Y + 2, "Menu", C_GOLD);

    for (uint8_t r = 0; r < MENU_ROWS; r++) {
        int y = MENU_TOP + r * MENU_ROW_H;
        bool selected = r == row;
        gfx_fillRoundRect(MENU_X + 3, y, MENU_W - 6, MENU_ROW_H - 2, 2, selected ? C_SLATE : C_DARK_BLUE);
        if (selected) {
            gfx_roundRect(MENU_X + 3, y, MENU_W - 6, MENU_ROW_H - 2, 2, C_GOLD);
        }
        static const char *const NAMES[MENU_ROWS] = {"Challenges", "Clear plot", "Alt mode", "Swap A/B", "Sound", "Music"};
        bool confirm = r == MENU_CLEAR && confirmClear;
        const char *name = !confirm ? NAMES[r] : swapAB ? "Sure? A again"
                                                        : "Sure? B again";
        bigText(MENU_X + 7, y + 2, name, confirm ? C_RED : C_WHITE);
        if (r >= MENU_ALT) {
            bool on = r == MENU_ALT ? altMode : r == MENU_SWAP  ? swapAB
                                      : r == MENU_SOUND ? soundOn()
                                                        : musicOn();
            bigText(MENU_X + MENU_W - 25, y + 2, on ? "On" : "Off", on ? C_GREEN : C_STONE);
        }
    }

    int fy = MENU_Y + h - 11;
    gfx_blit(SPR_BTN_PRIMARY, MENU_X + 4, fy, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    gfx_text(MENU_X + 21, fy + 7, "OK", C_WHITE);
    gfx_blit(SPR_BTN_SECONDARY, MENU_X + 50, fy, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    gfx_text(MENU_X + 67, fy + 7, "Close", C_WHITE);
}
