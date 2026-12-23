#include "SaveGame.h"
#include "Game.h"
#include "../map/Map.h"
#include "../ui/Dialog.h"
#include "../ui/Ui.h"

// Our records among the ones of every game ever on the console; bump the version when SaveData changes.
static const uint32_t SAVE_MAGIC = save::magic("DMIN");
#define SAVE_VERSION 1

// Autosave at most this often while something changes: each save wears the flash a little.
#define AUTOSAVE_FRAMES (60 * 60) // 1 min at 60 FPS

#define CELLS (MAP_TILES_WIDTH * MAP_MAX_HEIGHT)

// One cell in 4 bits: the entity type (ENTITY_NONE .. ENTITY_SMELTER) << 2 | its direction.
// Ramps are not saved: initEntities puts them back.
struct SaveData {
    GameState game;
    uint8_t cells[CELLS / 2]; // cell i = x * MAP_MAX_HEIGHT + y; even i in the low nibble
    uint8_t cursorX, cursorY;
};
static_assert(sizeof(SaveData) <= save::MAX_DATA, "save data must fit one flash page");
static_assert(ENTITY_SMELTER <= 3, "a saved entity type has 2 bits");

static bool saveRequested = false;
static uint16_t framesSinceSave = 0;

static void saveNow() {
    SaveData d = {};
    gameGetState(d.game);
    for (int x = 0; x < MAP_TILES_WIDTH; x++) {
        for (int y = 0; y < MAP_MAX_HEIGHT; y++) {
            Entity *e = getEntityAt(x, y);
            if (!e || e->type == ENTITY_RAMP || e->type > 3) {
                continue;
            }
            int i = x * MAP_MAX_HEIGHT + y;
            uint8_t cell = (uint8_t)(e->type << 2 | (e->direction & 3));
            d.cells[i / 2] |= (i & 1) ? cell << 4 : cell;
        }
    }
    d.cursorX = cursorX;
    d.cursorY = cursorY;
    save::store(SAVE_MAGIC, SAVE_VERSION, d);
    gameDirty = false;
    saveRequested = false;
    framesSinceSave = 0;
}

bool loadGame() {
    SaveData d;
    if (!save::load(SAVE_MAGIC, SAVE_VERSION, d)) {
        return false;
    }
    gameSetState(d.game);
    for (int x = 0; x < MAP_TILES_WIDTH; x++) {
        for (int y = 0; y < MAP_MAX_HEIGHT; y++) {
            int i = x * MAP_MAX_HEIGHT + y;
            uint8_t cell = (i & 1) ? d.cells[i / 2] >> 4 : d.cells[i / 2] & 0x0F;
            uint8_t type = cell >> 2;
            if (type != ENTITY_NONE && isRowOwned(y)) {
                placeEntity(x, y, type, cell & 3);
            }
        }
    }
    if (d.cursorX < MAP_TILES_WIDTH && isRowOwned(d.cursorY)) {
        cursorX = d.cursorX;
        cursorY = d.cursorY;
        scrollToRow(cursorY);
        mapScrollY = mapOffset * GRID_SIZE; // no scrolling in from the top
    }
    dialogToast("Welcome back!");
    return true;
}

void updateSave() {
    if (framesSinceSave < UINT16_MAX) {
        framesSinceSave++;
    }
    if (saveRequested || (gameDirty && framesSinceSave >= AUTOSAVE_FRAMES)) {
        saveNow();
    }
}

void requestSave() {
    if (gameDirty) {
        saveRequested = true;
    }
}

void newGame() {
    dialogClear();
    initMap();
    initEntities();
    initUi();
    initGame();
    saveRequested = true; // the old save is gone at once
}
