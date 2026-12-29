#include "SaveGame.h"
#include "Game.h"
#include "../map/Plot.h"
#include <mine/entities/Entity.h>
#include <mine/game/SavedMachines.h>
#include <mine/ui/Builder.h>
#include <mine/ui/Dialog.h>
#include "../ui/Ui.h"

// Our records among the ones of every game ever on the console; bump the version when SaveData changes.
static const uint32_t SAVE_MAGIC = save::magic("DMIN");
#define SAVE_VERSION 5 // a save of another version is not read: the game starts anew

// Autosave at most this often while something changes: each save wears the flash a little.
#define AUTOSAVE_FRAMES (30 * 60) // 1 min: updateSave runs with the drawing, 30 times a second

struct SaveData {
    GameState game;
    uint8_t cursorX, cursorY;
    uint8_t blasted[MAP_BLAST_BYTES]; // rocks blown up (mapGetBlasted)
    uint8_t machines[MACHINE_BYTES];
};
static_assert(sizeof(SaveData) <= save::MAX_DATA, "save data must fit one flash page");

static bool saveRequested = false;
static uint16_t framesSinceSave = 0;

static void saveNow() {
    SaveData d = {};
    gameGetState(d.game);
    mapGetBlasted(d.blasted);
    packMachines(d.machines);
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
    unpackMachines(d.machines);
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
    initPlot();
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
