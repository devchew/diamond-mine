#include "ChallengeList.h"
#include "MineList.h"
#include <mine/sprites/ui.h>
#include <mine/ui/Dialog.h>
#include <mine/ui/Widgets.h>
#include "../game/Game.h"
#include <mine/game/Items.h>
#include "../game/SaveGame.h"
#include <mine/game/Sounds.h>

#define ROW_H 20 // a line of the 5x7 font, then a line of the small one
#define LIST_TOP 14
#define ROWS_VISIBLE 5 // on screen at once: the list scrolls with the selection

static bool open = false;
static uint8_t row = 0;
static uint8_t firstRow = 0; // the top row on screen

static void scrollToSelected() {
    if (row < firstRow) {
        firstRow = row;
    } else if (row >= firstRow + ROWS_VISIBLE) {
        firstRow = row - ROWS_VISIBLE + 1;
    }
}

void openChallengeList() {
    gameStop();
    machinesOn = false; // the title leaves them on
    requestSave(); // the mine, before another challenge takes its place
    open = true;
    uint8_t last = currentChallenge != CHALLENGE_NONE ? currentChallenge : savedChallenge();
    row = last != CHALLENGE_NONE ? last : 0;
    scrollToSelected();
    sfx(Sfx::Open);
}

void closeChallengeList() {
    open = false;
}

bool challengeListOpen() {
    return open;
}

// How to play, for somebody who has never finished a challenge; once each time the console is switched on.
static void introduce() {
    static bool told = false;
    for (const Record &r : records) {
        told |= r.time != 0;
    }
    if (told) {
        return;
    }
    told = true;
    dialogPush("How to play", "Put drills on ore\nand lay belts up to\nan orange ramp.\nEvery machine costs\nmoney, but there is\nno limit.");
    dialogPush("How to play", "START runs the\nmine: no changes\nfrom then on! Make\nit cheap, or make\nit fast: both are\nrecords.");
    dialogPush("Controls", swapAB ? "D-pad: move\nA: build\nHold A + D-pad:\n  a line of belts\nB: rotate\nSELECT: machine\nHold START: menu"
                                  : "D-pad: move\nB: build\nHold B + D-pad:\n  a line of belts\nA: rotate\nSELECT: machine\nHold START: menu");
}

void updateChallengeList() {
    if (chgame.justPressed(BTN_TURN) && currentChallenge != CHALLENGE_NONE) {
        open = false; // back to the mine
        sfx(Sfx::Close);
        return;
    }
    if (chgame.justPressed(UP_BUTTON)) {
        row = row > 0 ? row - 1 : challengeCount - 1;
    }
    if (chgame.justPressed(DOWN_BUTTON)) {
        row = row < challengeCount - 1 ? row + 1 : 0;
    }
    if (chgame.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        sfx(Sfx::Cursor);
    }
    scrollToSelected();
    if (chgame.justPressed(SELECT_BUTTON)) {
        openMineList(row);
        return;
    }
    if (chgame.justPressed(BTN_DO) || chgame.justPressed(START_BUTTON)) {
        open = false;
        if (row != currentChallenge) { // else its mine is still there
            openChallenge(row);
        }
        sfx(Sfx::Open);
        static char goal[32]; // the toast keeps the pointer
        char *p = fmtStr(goal, "Deliver ");
        p = fmtInt(p, challenge().amount);
        p = fmtStr(p, " x ");
        fmtStr(p, itemName(challenge().item));
        dialogToast(goal);
        introduce();
    }
}

int drawListRow(uint8_t i, bool selected) {
    int y = LIST_TOP + i * ROW_H;
    gfx_fillRoundRect(2, y, 119, ROW_H - 2, 2, selected ? C_SLATE : C_BLACK); // the right edge keeps the scroll arrows
    gfx_roundRect(2, y, 119, ROW_H - 2, 2, selected ? C_GOLD : C_STONE);
    return y;
}

void drawStars(int y, uint8_t stars) {
    for (uint8_t i = 0; i < 3; i++) {
        drawStar(95 + i * 8, y, stars & (1 << i));
    }
}

static void drawRow(uint8_t r) {
    const Challenge &c = CHALLENGES[r];
    const Record &best = records[r];
    int y = drawListRow(r - firstRow, r == row);
    bigText(6, y + 2, c.name, C_WHITE);
    drawStars(y + 2, starsFor(c, best));

    char buf[24];
    gfx_fillRect(4, y + 9, 10, 8, C_EARTH); // coal does not show on black
    gfx_blit(SPR_ITEMS[c.item], 5, y + 9, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
    char *p = fmtInt(buf, c.amount);
    p = fmtStr(p, "  ");
    p = fmtInt(p, MAP_TILES_WIDTH);
    p = fmtStr(p, "x");
    fmtInt(p, c.rows);
    gfx_text(15, y + 15, buf, C_METAL);
    if (best.time) {
        p = fmtMoney(buf, best.cost);
        p = fmtStr(p, "  ");
        fmtTenths(p, best.time);
        gfx_text(118 - gfx_textWidth(buf), y + 15, buf, C_GOLD);
    }
}

// Small arrows on the right edge.
void drawListArrows(bool up, bool down) {
    if (up) {
        gfx_pixel(124, LIST_TOP, C_GOLD);
        gfx_hline(123, LIST_TOP + 1, 3, C_GOLD);
        gfx_hline(122, LIST_TOP + 2, 5, C_GOLD);
    }
    if (down) {
        int y = LIST_TOP + ROWS_VISIBLE * ROW_H - 5;
        gfx_hline(122, y, 5, C_GOLD);
        gfx_hline(123, y + 1, 3, C_GOLD);
        gfx_pixel(124, y + 2, C_GOLD);
    }
}

void drawChallengeList() {
    drawPage("Challenges");
    for (uint8_t r = firstRow; r < challengeCount && r < firstRow + ROWS_VISIBLE; r++) {
        drawRow(r);
    }
    drawListArrows(firstRow > 0, firstRow + ROWS_VISIBLE < challengeCount);
    drawPageButtons("Play", currentChallenge != CHALLENGE_NONE ? "Back" : nullptr);
    gfx_blit(SPR_BUTTON_SELECT, 96, 117, SPR_BUTTON_SELECT_W, SPR_BUTTON_SELECT_H, SPRITE_TRANSPARENT);
    gfx_text(114, 124, "SD", C_WHITE);
}
