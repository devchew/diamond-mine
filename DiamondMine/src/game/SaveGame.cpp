#include "SaveGame.h"
#include "Game.h"
#include "../map/Map.h"
#include "../ui/Dialog.h"
#include "../ui/Ui.h"

// Our records among the ones of every game ever on the console; bump the version when SaveData changes.
static const uint32_t SAVE_MAGIC = save::magic("DMIN");
#define SAVE_VERSION 4 // 2: machines as a list; 3: dynamite and the rocks blown up; 4: splitter, belt level, ore hints

// Autosave at most this often while something changes: each save wears the flash a little.
#define AUTOSAVE_FRAMES (30 * 60) // 1 min: updateSave runs with the drawing, 30 times a second

#define CELLS (MAP_TILES_WIDTH * MAP_MAX_HEIGHT)
#define SAVED_MACHINES (MAX_ENTITIES - LOADING_BAY_DOCK_COUNT) // the ramps are not saved: initEntities puts them back

// A machine the player built: where and what.
struct SavedMachine {
    uint8_t cell;    // y * MAP_TILES_WIDTH + x
    uint8_t typeDir; // ENTITY_* << 2 | direction
};

struct SaveData {
    GameState game;
    uint8_t cursorX, cursorY;
    uint8_t blasted[MAP_BLAST_BYTES]; // rocks blown up (mapGetBlasted)
    uint8_t machineCount;
    SavedMachine machines[SAVED_MACHINES];
};
static_assert(sizeof(SaveData) <= save::MAX_DATA, "save data must fit one flash page");
static_assert(CELLS <= 256, "a saved cell is one byte");
static_assert(ENTITY_TYPE_COUNT <= 64, "a saved entity type has 6 bits");

static bool saveRequested = false;
static uint16_t framesSinceSave = 0;

static void saveNow() {
    SaveData d = {};
    gameGetState(d.game);
    mapGetBlasted(d.blasted);
    for (int i = 0; i < MAX_ENTITIES && d.machineCount < SAVED_MACHINES; i++) {
        const Entity &e = entities[i];
        if (e.type == ENTITY_NONE || e.type == ENTITY_RAMP) {
            continue;
        }
        d.machines[d.machineCount++] = {(uint8_t)(e.y * MAP_TILES_WIDTH + e.x), (uint8_t)(e.type << 2 | (e.direction & 3))};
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
    mapSetBlasted(d.blasted); // before the machines: some stand where a rock was
    for (int i = 0; i < d.machineCount && i < SAVED_MACHINES; i++) {
        const SavedMachine &m = d.machines[i];
        int x = m.cell % MAP_TILES_WIDTH, y = m.cell / MAP_TILES_WIDTH;
        uint8_t type = m.typeDir >> 2;
        if (type < ENTITY_TYPE_COUNT && type != ENTITY_RAMP && isRowOwned(y)) {
            placeEntity(x, y, type, m.typeDir & 3);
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

void saveGameNow() {
    saveRequested = true;
}

// An empty plot, whatever was there before.
static void clearGame() {
    dialogClear();
    initMap();
    initEntities();
    initUi();
    gameDirty = false;
}

void startGame() {
    clearGame();
    if (!loadGame()) {
        initGame();
    }
}

void newGame() {
    clearGame();
    initGame();
    saveRequested = true; // the old save is gone at once
}
