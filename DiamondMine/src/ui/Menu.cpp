#include "Menu.h"
#include "Dialog.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"
#include "../sprites/ui.h"

#define MENU_SAVE 0
#define MENU_ALT 1
#define MENU_SWAP 2
#define MENU_SOUND 3
#define MENU_MUSIC 4
#define MENU_NEW_GAME 5
#define MENU_ROWS 6

#define MENU_X 14
#define MENU_W 100
#define MENU_Y 10
#define MENU_ROW_H 13
#define MENU_TOP (MENU_Y + 14) // the first row, under the title

static bool open = false;
static uint8_t row = 0;
static bool confirmNewGame = false; // A pressed once on "New game": the next A starts over

bool menuOpen() {
    return open;
}

void openMenu() {
    open = true;
    sfx(Sfx::Open);
    row = 0;
    confirmNewGame = false;
}

void updateMenu() {
    if (chgame.justPressed(BTN_TURN) || chgame.justPressed(START_BUTTON)) {
        open = false;
        sfx(Sfx::Close);
        return;
    }
    if (chgame.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        confirmNewGame = false;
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
    if (row == MENU_SAVE) {
        saveGameNow();
        open = false;
        dialogToast("Game saved");
    } else if (row == MENU_ALT || row == MENU_SWAP) {
        bool &on = row == MENU_ALT ? altMode : swapAB;
        on = !on;
        gameDirty = true; // kept with the game
    } else if (row == MENU_SOUND) {
        setSoundOn(!soundOn());
        gameDirty = true;
    } else if (row == MENU_MUSIC) {
        setMusicOn(!musicOn());
        gameDirty = true;
    } else if (confirmNewGame) {
        open = false;
        newGame();
    } else {
        confirmNewGame = true;
    }
    sfx(Sfx::Pick); // last: heard when the sound has just come on
}

// In the built-in 5x7 font (y = the top of the glyphs), like the shop and the messages.
static void bigText(int x, int y, const char *s, uint8_t c) {
    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr);
    gfx_text(x, y, s, c);
    gfx_setFont(gameFont);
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
        const char *name = r == MENU_SAVE ? "Save game" : r == MENU_ALT               ? "Alt mode"
                                                      : r == MENU_SWAP                ? "Swap A/B"
                                                      : r == MENU_SOUND               ? "Sound"
                                                      : r == MENU_MUSIC               ? "Music"
                                                      : !(selected && confirmNewGame) ? "New game"
                                                      : swapAB                        ? "Sure? A again"
                                                                                      : "Sure? B again";
        bigText(MENU_X + 7, y + 2, name, r == MENU_NEW_GAME && confirmNewGame ? C_RED : C_WHITE);
        if (r == MENU_ALT || r == MENU_SWAP || r == MENU_SOUND || r == MENU_MUSIC) {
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
