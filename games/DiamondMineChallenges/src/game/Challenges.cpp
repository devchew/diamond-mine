#include "Challenges.h"
#include <mine/game/Items.h>

// The plots, top to bottom, one row of MAP_TILES_WIDTH a line. The first row is right below the loading bay,
// whose ramps are over the last three columns.
//   . earth   s stone   c coal   i iron ore   p copper ore   v silver ore   d diamonds
// `bash scripts/test.sh` checks them, and tells which stars are within reach.

static const char FIRST_SHIFT[] =
    "........"
    ".c....c."
    "...c...."
    "c....c..";

static const char COAL_RUSH[] =
    "........"
    ".s....s."
    ".c...c.."
    "...c...c"
    ".c..s.c."
    "c..c...c";

static const char ROCKY_ROAD[] =
    "..s.s.ss" // only one ramp can be reached
    ".s....s."
    "..ss.s.."
    "c.s..s.c"
    "..s.ss.."
    ".s......"
    "...s.cs."
    "c.....s.";

static const char IRON_WORKS[] =
    "........"
    "..i...s."
    ".....s.."
    "i...i..."
    "..s...i."
    ".i..i...";

static const char COPPER_WIRE[] =
    "........"
    "...s.s.."
    ".p....s."
    "...p...."
    ".s...s.p"
    "p...p..."
    "...s..p."
    ".p......";

static const char LONG_HAUL[] =
    "........"
    ".s...s.."
    "...s...s"
    ".....s.."
    "s..s...."
    "..s...s."
    ".....s.."
    ".s.s...."
    "......s."
    "s...s..."
    "..s....s"
    ".....s.."
    ".p..p..p"
    "p..p..p.";

static const char STEEL_TOWN[] =
    "........"
    "...s...."
    ".i....i."
    "....i..."
    ".s....s."
    "i..i...i"
    "........"
    ".i..s.i."
    "...i...."
    "i....i.i";

static const char SILVER_SPOON[] =
    "........"
    "..s..s.."
    "......s."
    ".v......"
    "...s.v.."
    "........"
    ".s..v..s"
    "v......v";

static const char SILVER_RUSH[] =
    "........"
    ".s....s."
    "....s..."
    "..v....."
    "......v."
    ".s.v...."
    ".....s.."
    "v......."
    "...v..v."
    ".s......"
    "..v.s..v"
    "v....v..";

static const char DIAMOND_MINE[] =
    "........"
    "s..s..s."
    "....s..."
    ".s....s."
    "...s...."
    "s....s.."
    "..s....s"
    "....s..."
    ".s....s."
    "...s...."
    "s.....s."
    "..s.s..."
    "......d."
    ".d.s...."
    "...d..s."
    "d....d.d";

#define PLOT(map) (sizeof(map) - 1) / MAP_TILES_WIDTH, map

const Challenge CHALLENGES[] = {
    // name, item, amount, plot, $ and seconds for the stars
    {"First shift", ITEM_COAL, 25, PLOT(FIRST_SHIFT), 30, 20},
    {"Coal rush", ITEM_COAL, 100, PLOT(COAL_RUSH), 40, 45},
    {"Rocky road", ITEM_COAL, 60, PLOT(ROCKY_ROAD), 55, 55},
    {"Iron works", ITEM_IRON_BAR, 20, PLOT(IRON_WORKS), 100, 25},
    {"Copper wire", ITEM_COPPER_BAR, 30, PLOT(COPPER_WIRE), 100, 40},
    {"Long haul", ITEM_COPPER_ORE, 50, PLOT(LONG_HAUL), 75, 55},
    {"Steel town", ITEM_IRON_BAR, 100, PLOT(STEEL_TOWN), 90, 70},
    {"Silver spoon", ITEM_SILVER_BAR, 15, PLOT(SILVER_SPOON), 180, 26},
    {"Silver rush", ITEM_SILVER_BAR, 50, PLOT(SILVER_RUSH), 180, 50},
    {"Diamond mine", ITEM_DIAMOND, 50, PLOT(DIAMOND_MINE), 75, 58},
};
const uint8_t challengeCount = sizeof(CHALLENGES) / sizeof(CHALLENGES[0]);
static_assert(sizeof(CHALLENGES) / sizeof(CHALLENGES[0]) <= MAX_CHALLENGES, "the save has no room for more records");
