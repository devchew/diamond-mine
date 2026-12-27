#include "Shop.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../map/Map.h"
#include "../sprites/icons.h"
#include "../sprites/ui.h"

// The rows of the shop, top to bottom.
static const uint8_t SHOP_ENTITIES[] = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_SPLITTER, ENTITY_CRUSHER};
static const uint8_t *const SHOP_ICONS[] = {SPR_CONVEYOR, SPR_DRILL, SPR_SMELTER, SPR_SPLITTER, SPR_CRUSHER};
#define SHOP_ENTITY_COUNT (sizeof(SHOP_ENTITIES) / sizeof(SHOP_ENTITIES[0]))
static_assert(sizeof(SHOP_ICONS) / sizeof(SHOP_ICONS[0]) == SHOP_ENTITY_COUNT, "an icon for every machine in the shop");
#define SHOP_ROW_BELTS SHOP_ENTITY_COUNT
#define SHOP_ROW_DYNAMITE (SHOP_ENTITY_COUNT + 1)
#define SHOP_ROW_LAND (SHOP_ENTITY_COUNT + 2)
#define SHOP_ROW_NEW_GAME (SHOP_ENTITY_COUNT + 3)
#define SHOP_ROWS (SHOP_ENTITY_COUNT + 4) // + faster belts, + dynamite, + land, + new game
#define SHOP_ROW_H 20                     // a line of the 5x7 font, then a line of the small one
#define SHOP_TOP 14
#define SHOP_VISIBLE 5 // rows on screen at once: the list scrolls with the selection

static bool open = false;
static uint8_t row = 0;
static uint8_t firstRow = 0; // the top row on screen
static uint8_t flash = 0;    // frames left of the "bought" / "can't" flash on the row
static bool flashOk = false;
static bool confirmNewGame = false; // A pressed once on "New game": the next A starts over

bool shopOpen() {
    return open;
}

void openShop() {
    open = true;
    flash = 0;
    confirmNewGame = false;
}

static bool rowAvailable(uint8_t r) {
    if (r == SHOP_ROW_NEW_GAME) {
        return true;
    }
    if (r == SHOP_ROW_DYNAMITE) {
        return dynamiteUnlocked();
    }
    if (r == SHOP_ROW_BELTS) {
        return beltUpgradeUnlocked(); // at the top speed it stays, with no price
    }
    return r == SHOP_ROW_LAND ? landForSale() : entityUnlocked(SHOP_ENTITIES[r]);
}

void updateShop() {
    if (flash) {
        flash--;
    }
    if (chgame.justPressed(B_BUTTON) || chgame.justPressed(START_BUTTON)) {
        open = false;
        requestSave(); // a good moment: what was bought is kept
        return;
    }
    if (chgame.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        confirmNewGame = false;
    }
    if (chgame.justPressed(UP_BUTTON)) {
        row = row > 0 ? row - 1 : SHOP_ROWS - 1;
    }
    if (chgame.justPressed(DOWN_BUTTON)) {
        row = row < SHOP_ROWS - 1 ? row + 1 : 0;
    }
    if (row < firstRow) {
        firstRow = row;
    } else if (row >= firstRow + SHOP_VISIBLE) {
        firstRow = row - SHOP_VISIBLE + 1;
    }
    if (chgame.justPressed(A_BUTTON)) {
        if (row == SHOP_ROW_NEW_GAME) {
            if (confirmNewGame) {
                open = false;
                newGame();
            } else {
                confirmNewGame = true;
            }
            return;
        }
        bool ok;
        if (row == SHOP_ROW_LAND) {
            ok = gameBuyLand();
            if (ok) {
                scrollToRow(currentMapHeight - 1); // show the new land when the shop closes
            }
        } else if (row == SHOP_ROW_DYNAMITE) {
            ok = gameBuyDynamite();
        } else if (row == SHOP_ROW_BELTS) {
            ok = gameBuyBeltUpgrade();
        } else {
            ok = gameBuyEntity(SHOP_ENTITIES[row]);
        }
        flash = 12;
        flashOk = ok;
    }
}

// Names, prices and the header are in the built-in 5x7 font (y = the top of the glyphs);
// the details under the names stay in the game's small font.
static void bigText(int x, int y, const char *s, uint8_t c) {
    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr);
    gfx_text(x, y, s, c);
    gfx_setFont(gameFont);
}

static int bigTextWidth(const char *s) {
    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr);
    int w = gfx_textWidth(s);
    gfx_setFont(gameFont);
    return w;
}

static void drawRow(uint8_t r) {
    int y = SHOP_TOP + (r - firstRow) * SHOP_ROW_H;
    bool selected = r == row;
    bool available = rowAvailable(r);
    uint8_t frame = selected ? (flash ? (flashOk ? C_GREEN : C_RED) : C_GOLD) : C_STONE;
    gfx_fillRoundRect(2, y, 119, SHOP_ROW_H - 2, 2, selected ? C_SLATE : C_BLACK); // the right edge keeps the scroll arrows
    gfx_roundRect(2, y, 119, SHOP_ROW_H - 2, 2, frame);

    if (r == SHOP_ROW_NEW_GAME) {
        gfx_fillRect(6, y + 5, 8, 8, C_RED); // a red stop as the icon
        gfx_rect(6, y + 5, 8, 8, C_WHITE);
        bool sure = selected && confirmNewGame;
        bigText(20, y + 2, sure ? "Sure? A again" : "New game", sure ? C_RED : C_WHITE);
        gfx_text(20, y + 15, "start over: lose it all", C_METAL);
        return;
    }

    char buf[24], *p;
    const char *name;
    uint16_t price;
    if (r == SHOP_ROW_LAND) {
        gfx_fillRect(5, y + 4, 10, 10, C_EARTH); // a patch of earth behind a fence as the icon
        gfx_hline(5, y + 6, 10, C_GOLD);
        gfx_vline(7, y + 5, 4, C_GOLD);
        gfx_vline(12, y + 5, 4, C_GOLD);
        name = "Land";
        price = landPrice();
        p = buf;
        if (landForSale()) {
            p = fmtStr(p, "2 more rows: ");
            p = fmtInt(p, currentMapHeight + 1);
            p = fmtStr(p, "-");
            fmtInt(p, currentMapHeight + MAP_LAND_STEP);
        } else {
            fmtStr(p, "all yours");
        }
    } else if (r == SHOP_ROW_BELTS) {
        gfx_blit(SPR_CONVEYOR, 6, y + 5, 8, 8, SPRITE_TRANSPARENT);
        name = "Fast belts";
        price = beltUpgradePrice();
        p = fmtStr(buf, "speed ");
        p = fmtInt(p, beltLevel + 1);
        if (beltUpgradeForSale()) {
            p = fmtStr(p, " > ");
            fmtInt(p, beltLevel + 2);
        } else {
            fmtStr(p, ": the top");
        }
    } else if (r == SHOP_ROW_DYNAMITE) {
        gfx_blit(SPR_DYNAMITE, 6, y + 5, SPR_DYNAMITE_W, SPR_DYNAMITE_H, SPRITE_TRANSPARENT);
        name = "Dynamite";
        price = dynamitePrice();
        p = fmtStr(buf, "blows up a rock, have ");
        fmtInt(p, dynamite);
    } else {
        uint8_t type = SHOP_ENTITIES[r];
        gfx_blit(SHOP_ICONS[r], 6, y + 5, 8, 8, SPRITE_TRANSPARENT);
        name = entityName(type);
        price = entityPrice(type);
        p = fmtStr(buf, "have ");
        fmtInt(p, stock[type]);
    }

    if (!available) {
        bigText(20, y + 2, "???", C_STONE);
        gfx_text(20, y + 15, r == SHOP_ROW_LAND ? "sold out" : "locked", C_STONE);
        return;
    }
    bigText(20, y + 2, name, C_WHITE);
    gfx_text(20, y + 15, buf, C_METAL);
    if (r == SHOP_ROW_BELTS && !beltUpgradeForSale()) {
        return; // nothing more to buy
    }
    char pb[12];
    fmtMoney(pb, price);
    bigText(118 - bigTextWidth(pb), y + 2, pb, money >= price ? C_GOLD : C_RED);
}

void drawShop() {
    if (!open) {
        return;
    }
    gfx_fillRect(0, 0, 128, 128, C_DARK_BLUE);
    gfx_fillRect(0, 0, 128, 11, C_DARK_EARTH);
    bigText(4, 2, "Shop", C_GOLD);
    char buf[16];
    fmtCash(buf, money);
    bigText(125 - bigTextWidth(buf), 2, buf, C_GOLD);

    for (uint8_t r = firstRow; r < SHOP_ROWS && r < firstRow + SHOP_VISIBLE; r++) {
        drawRow(r);
    }
    // more rows above / below: small arrows on the right edge
    if (firstRow > 0) {
        gfx_pixel(124, SHOP_TOP, C_GOLD);
        gfx_hline(123, SHOP_TOP + 1, 3, C_GOLD);
        gfx_hline(122, SHOP_TOP + 2, 5, C_GOLD);
    }
    if (firstRow + SHOP_VISIBLE < SHOP_ROWS) {
        int y = SHOP_TOP + SHOP_VISIBLE * SHOP_ROW_H - 5;
        gfx_hline(122, y, 5, C_GOLD);
        gfx_hline(123, y + 1, 3, C_GOLD);
        gfx_pixel(124, y + 2, C_GOLD);
    }

    gfx_fillRect(0, 116, 128, 12, C_STONE);
    gfx_blit(SPR_BUTTON_A, 1, 117, SPR_BUTTON_A_W, SPR_BUTTON_A_H, SPRITE_TRANSPARENT);
    gfx_text(20, 124, "Buy", C_WHITE);
    gfx_blit(SPR_BUTTON_B, 46, 117, SPR_BUTTON_B_W, SPR_BUTTON_B_H, SPRITE_TRANSPARENT);
    gfx_text(63, 124, "Close", C_WHITE);
}
