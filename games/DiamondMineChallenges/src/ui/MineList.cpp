#include "MineList.h"
#include "ChallengeList.h"
#include <mine/game/Sounds.h>
#include <mine/ui/Dialog.h>
#include <mine/ui/Widgets.h>
#include "../game/MineCard.h"

static bool open = false;
static uint8_t of = 0;       // the challenge
static uint16_t row = 0;     // 0 = the newest
static bool opening = false; // a mine was asked for, not a page
static bool asked = false;   // to put the mine in place of the player's: once more does it

static uint16_t pageOf(uint16_t r) {
    return r - r % CARD_ROWS;
}

static void load() {
    opening = false;
    cardListMines(of, pageOf(row));
}

void openMineList(uint8_t challenge) {
    open = true;
    of = challenge;
    row = 0;
    load();
    sfx(Sfx::Open);
}

bool mineListOpen() {
    return open;
}

// The page has come and there is something on it.
static bool listed() {
    return cardState == CardState::Ok && !opening && cardCount > 0;
}

static void select(uint16_t to) {
    uint16_t page = pageOf(row);
    row = to;
    if (pageOf(row) != page) {
        load();
    }
    sfx(Sfx::Cursor);
}

void updateMineList() {
    if (cardState == CardState::Busy) {
        return;
    }
    if (opening && cardState == CardState::Ok) { // it is on the plot
        opening = false;
        open = false;
        asked = false;
        return;
    }
    if (chgame.justPressed(BTN_TURN)) {
        open = false;
        sfx(Sfx::Close);
        return;
    }
    const bool pick = chgame.justPressed(BTN_DO) || chgame.justPressed(START_BUTTON);
    if (!listed()) {
        if (pick) {
            row = 0;
            load(); // again
            sfx(Sfx::Pick);
        }
        return;
    }
    if (row >= cardCount) {
        row = 0; // fewer than there were
        load();
        return;
    }
    if (chgame.justPressed(UP_BUTTON)) {
        select(row > 0 ? row - 1 : cardCount - 1);
    } else if (chgame.justPressed(DOWN_BUTTON)) {
        select(row < cardCount - 1 ? row + 1 : 0);
    } else if (chgame.justPressed(LEFT_BUTTON)) {
        select(row > CARD_ROWS ? row - CARD_ROWS : 0);
    } else if (chgame.justPressed(RIGHT_BUTTON)) {
        select(cardCount - 1 - row > CARD_ROWS ? row + CARD_ROWS : cardCount - 1);
    } else if (pick) {
        const CardRow &r = cardRows[row % CARD_ROWS];
        if (r.result.time == 0) {
            sfx(Sfx::Deny);
            return;
        }
        opening = true;
        cardOpenMine(of, r.number);
        sfx(Sfx::Pick);
    }
}

static char *fmtNumber(char *p, uint32_t number) {
    p = fmtStr(p, "#");
    return fmtInt(p, number);
}

static const char *message() {
    switch (cardState) {
    case CardState::Busy:
        return "Reading the card";
    case CardState::Ok:
        return opening ? "" : "No mines here yet.\n\nEvery one you\nfinish is saved,\nif there is a card\nin the slot.";
    case CardState::NoCard:
        return "No SD card.\n\nPut one in to keep\nevery mine you\nfinish.";
    case CardState::NoFormat:
        return "This card cannot\nbe used.\n\nFormat it as FAT32\non a computer.";
    case CardState::Damaged:
        return "This mine cannot\nbe built: its file\nis damaged.";
    default:
        return "The card cannot\nbe read.";
    }
}

void drawMineList() {
    drawPage(CHALLENGES[of].name);
    if (!listed()) {
        bigText(8, 24, message(), C_WHITE);
        drawPageButtons(cardState == CardState::Busy ? "" : "Again", "Back");
        return;
    }
    char buf[24];
    char *p = fmtInt(buf, row + 1);
    p = fmtStr(p, "/");
    fmtInt(p, cardCount);
    gfx_text(124 - gfx_textWidth(buf), 8, buf, C_WHITE);

    const uint16_t first = pageOf(row);
    for (uint8_t i = 0; i < CARD_ROWS && first + i < cardCount; i++) {
        const CardRow &r = cardRows[i];
        int y = drawListRow(i, first + i == row);
        fmtNumber(buf, r.number);
        bigText(6, y + 5, buf, C_WHITE);
        if (r.result.time == 0) {
            gfx_text(118 - gfx_textWidth("Damaged file"), y + 11, "Damaged file", C_RED);
            continue;
        }
        drawStars(y + 2, starsFor(CHALLENGES[of], r.result));
        p = fmtMoney(buf, r.result.cost);
        p = fmtStr(p, "  ");
        fmtTenths(p, r.result.time);
        gfx_text(118 - gfx_textWidth(buf), y + 15, buf, C_GOLD);
    }
    drawListArrows(first > 0, first + CARD_ROWS < cardCount);
    drawPageButtons("Look", "Back");
}

bool updateWatch() {
    if (chgame.justPressed(BTN_TURN)) {
        if (asked) {
            asked = false;
        } else {
            watchLeave();
            open = true;
        }
        sfx(Sfx::Close);
        return true;
    }
    if (chgame.justPressed(BTN_DO)) {
        if (!asked) {
            asked = true;
            sfx(Sfx::Pick);
            return true;
        }
        asked = false;
        watchKeep();
        closeChallengeList();
        dialogToast("Now it is yours to change");
        sfx(Sfx::Open);
        return true;
    }
    if (chgame.justPressed(START_BUTTON | UP_BUTTON | DOWN_BUTTON)) {
        asked = false;
    }
    return false;
}

void drawWatch() {
    gfx_fillRect(0, 98, 128, 18, C_DARK_BLUE);
    gfx_hline(0, 98, 128, C_GOLD);
    if (asked) {
        gfx_text(4, 106, "This takes the place of", C_WHITE);
        gfx_text(4, 113, "your own mine. Sure?", C_WHITE);
        return;
    }
    const CardRow &r = cardRows[row % CARD_ROWS];
    char buf[24];
    fmtNumber(buf, r.number);
    bigText(4, 103, buf, C_WHITE);
    drawStars(100, starsFor(challenge(), r.result));
    char *p = fmtMoney(buf, r.result.cost);
    p = fmtStr(p, "  ");
    fmtTenths(p, r.result.time);
    gfx_text(118 - gfx_textWidth(buf), 114, buf, C_GOLD);
}
