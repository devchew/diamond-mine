#include "Summary.h"
#include "ChallengeList.h"
#include <mine/ui/Widgets.h>
#include "../game/Game.h"
#include <mine/game/Sounds.h>
#include <mine/sprites/icons.h>

struct Line {
    uint8_t type;
    const uint8_t *icon;
};
static const Line LINES[] = {
    {ENTITY_CONVEYOR, SPR_CONVEYOR},
    {ENTITY_DRILL, SPR_DRILL},
    {ENTITY_SMELTER, SPR_SMELTER},
    {ENTITY_SPLITTER, SPR_SPLITTER},
    {ENTITY_CRUSHER, SPR_CRUSHER},
};

#define GUARD_FRAMES 30 // a button pressed for the run does not close it at once
static uint8_t openFrames = 0;

void updateSummary() {
    if (openFrames < GUARD_FRAMES) {
        openFrames++;
        return;
    }
    if (chgame.justPressed(BTN_DO) || chgame.justPressed(START_BUTTON)) {
        gameStop();
        sfx(Sfx::Close);
    } else if (chgame.justPressed(BTN_TURN)) {
        openChallengeList();
    } else {
        return;
    }
    openFrames = 0;
}

// A star, what was reached, and under it what the star takes and the record.
static void drawResult(int y, uint8_t star, const char *label, const char *value, const char *goal, const char *best) {
    drawStar(4, y, starsFor(challenge(), gameResult()) & star);
    bigText(15, y, label, C_WHITE);
    bigText(51, y, value, C_GOLD);
    char buf[32];
    char *p = fmtStr(buf, "star: ");
    p = fmtStr(p, goal);
    if (!(gameNewRecords() & star)) {
        p = fmtStr(p, "   best: ");
        fmtStr(p, best);
    }
    gfx_text(15, y + 14, buf, C_METAL);
    if (gameNewRecords() & star) {
        gfx_text(80, y + 14, "NEW RECORD", C_GREEN);
    }
}

void drawSummary() {
    const Challenge &c = challenge();
    const Record &best = records[currentChallenge];
    drawPage(c.name);

    int y = 14;
    char buf[12], goal[12], record[12];
    for (const Line &l : LINES) {
        uint8_t n = entityCount(l.type);
        if (n == 0) {
            continue;
        }
        gfx_blit(l.icon, 4, y, 8, 8, SPRITE_TRANSPARENT);
        gfx_text(15, y + 6, entityName(l.type), C_WHITE);
        char *p = fmtStr(buf, "x");
        fmtInt(p, n);
        gfx_text(60, y + 6, buf, C_METAL);
        fmtMoney(buf, n * entityPrice(l.type));
        gfx_text(124 - gfx_textWidth(buf), y + 6, buf, C_GOLD);
        y += 9;
    }

    gfx_hline(4, 60, 120, C_STONE);
    drawStar(4, 64, true);
    bigText(15, 64, "Delivered", C_WHITE);

    fmtMoney(buf, gameResult().cost);
    fmtMoney(goal, c.starCost);
    fmtMoney(record, best.cost);
    drawResult(76, STAR_COST, "Cost", buf, goal, record);

    fmtTenths(buf, gameResult().time);
    fmtTime(goal, c.starTime);
    fmtTenths(record, best.time);
    drawResult(96, STAR_TIME, "Time", buf, goal, record);

    drawPageButtons("Edit", "Challenges");
}
