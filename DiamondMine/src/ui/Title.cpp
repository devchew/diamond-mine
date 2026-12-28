#include "Title.h"
#include "../../config.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"
#include "../map/Map.h"
#include "../sprites/ui.h"

#define TITLE_ROWS 8        // rows on screen, the whole of it: no hotbar here
#define TITLE_SCROLL 1      // the map's first row on screen: the loading bay's docks, its roof is cut off
#define TITLE_MAP_ROWS (TITLE_SCROLL + TITLE_ROWS)
#define FENCE_Y 101         // below it: land not bought yet, with the START sign on it
#define WARM_UP_FRAMES 1200 // the mine has run this long when it shows, so its belts are full

static bool open = false;
static bool canContinue = false;

struct TitleCell {
    uint8_t x, y;
    uint8_t what; // MAP_* or ENTITY_*
    uint8_t direction;
};

static const TitleCell TILES[] = {
    {0, 3, MAP_SILVER, 0},
    {2, 4, MAP_COPPER, 0},
    {1, 5, MAP_SILVER, 0}, // under the drill
    {4, 5, MAP_IRON, 0},
    {6, 3, MAP_DIAMOND, 0},
};

// Silver, split in two: the upper half goes as it is, the lower one is crushed, then smelted. They meet on
// the way up to the ramp.
static const TitleCell MACHINES[] = {
    {1, 5, ENTITY_DRILL, 1},
    {2, 5, ENTITY_CONVEYOR, 1},
    {3, 5, ENTITY_SPLITTER, 1},
    // the upper line
    {3, 4, ENTITY_CONVEYOR, 1},
    {4, 4, ENTITY_CONVEYOR, 1},
    {5, 4, ENTITY_CONVEYOR, 1},
    {6, 4, ENTITY_CONVEYOR, 1},
    // the lower line
    {3, 6, ENTITY_CONVEYOR, 1},
    {4, 6, ENTITY_CRUSHER, 1},
    {5, 6, ENTITY_CONVEYOR, 1},
    {6, 6, ENTITY_SMELTER, 1},
    // up to the ramp
    {7, 6, ENTITY_CONVEYOR, 0},
    {7, 5, ENTITY_CONVEYOR, 0},
    {7, 4, ENTITY_CONVEYOR, 0},
    {7, 3, ENTITY_CONVEYOR, 0},
    {7, 2, ENTITY_CONVEYOR, 0},
};

void openTitle(bool hasSave) {
    open = true;
    canContinue = hasSave;
    altMode = false; // no progress bars here; startGame loads the setting again

    initMap(); // for the loading bay; the plot below it is ours
    mapOffset = TITLE_SCROLL;
    mapScrollY = TITLE_SCROLL * GRID_SIZE;
    currentMapHeight = TITLE_MAP_ROWS;
    for (int x = 0; x < MAP_TILES_WIDTH; x++) {
        for (int y = TITLE_SCROLL + 1; y < TITLE_MAP_ROWS; y++) {
            base_map[x][y] = MAP_EMPTY;
        }
    }
    for (const TitleCell &t : TILES) {
        base_map[t.x][t.y] = t.what;
    }
    initEntities(); // the ramps too
    for (const TitleCell &m : MACHINES) {
        placeEntity(m.x, m.y, m.what, m.direction);
    }
    for (int i = 0; i < WARM_UP_FRAMES; i++) {
        updateEntities();
    }
}

bool titleOpen() {
    return open;
}

void updateTitle() {
    if (chgame.justPressed(START_BUTTON)) {
        open = false;
        startGame();
        sfx(Sfx::Open);
    }
}

void drawTitle() {
    drawMap(TITLE_ROWS);
    drawEntities();

    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr); // built-in 5x7: y is the top of the glyphs
    gfx_blit(SPR_DIAMOND_ICON, 30, 23, SPR_DIAMOND_ICON_W, SPR_DIAMOND_ICON_H, SPRITE_TRANSPARENT);
    gfx_text(48, 23, "Diamond", C_WHITE);
    gfx_text(48, 32, "Mine", C_WHITE);

    drawLockedLand(FENCE_Y, 128 - FENCE_Y, true);
    gfx_fillRoundRect(20, 108, 82, 16, 3, C_DARK_EARTH);
    gfx_blit(SPR_BUTTON_START, 23, 111, SPR_BUTTON_START_W, SPR_BUTTON_START_H, SPRITE_TRANSPARENT);
    gfx_text(40, 112, canContinue ? "Continue" : "Start game", C_WHITE);
    gfx_setFont(gameFont);
}
