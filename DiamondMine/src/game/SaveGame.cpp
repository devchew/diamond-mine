#include "SaveGame.h"
#include "Game.h"
#include "Sounds.h"
#include "../map/Map.h"
#include "../ui/Ui.h"

// Our records among the ones of every game ever on the console; bump the version when SaveData changes.
static const uint32_t SAVE_MAGIC = save::magic("DMCH");
#define SAVE_VERSION 1 // a save of another version is not read: the records start anew

// Autosave at most this often while something changes: each save wears the flash a little.
#define AUTOSAVE_FRAMES (30 * 60) // 1 min: updateSave runs with the drawing, 30 times a second

// The machines: every cell below the loading bay, row by row, in CELL_BITS bits: ENTITY_* << 2 | direction,
// 0 = nothing there. So a full plot takes no more than an empty one. The ramps are not saved: initEntities
// puts them back.
#define CELL_BITS 5
#define CELLS (MAP_TILES_WIDTH * (MAP_MAX_HEIGHT - LOADING_BAY_ROWS))
#define MACHINE_BYTES ((CELLS * CELL_BITS + 7) / 8)
static_assert(ENTITY_TYPE_COUNT <= 1 << (CELL_BITS - 2), "a saved machine's type has 3 bits");

struct SaveData {
    uint8_t flags; // FLAG_*
    uint8_t challenge;
    uint8_t cursorX, cursorY;
    Record records[MAX_CHALLENGES];
    uint8_t machines[MACHINE_BYTES]; // of `challenge`
};
#define FLAG_ALT 1
#define FLAG_SWAP 2
#define FLAG_MUTE 4
#define FLAG_NO_MUSIC 8
static_assert(sizeof(SaveData) <= save::MAX_DATA, "save data must fit one flash page");

// A cell's bits can run on into the next byte.
static void putCell(uint8_t *machines, int cell, uint8_t value) {
    int bit = cell * CELL_BITS;
    uint16_t v = value << (bit % 8);
    machines[bit / 8] |= v;
    if (v > 0xFF) {
        machines[bit / 8 + 1] |= v >> 8;
    }
}

static uint8_t getCell(const uint8_t *machines, int cell) {
    int bit = cell * CELL_BITS;
    uint16_t v = machines[bit / 8];
    if (bit % 8 + CELL_BITS > 8) {
        v |= machines[bit / 8 + 1] << 8;
    }
    return v >> (bit % 8) & ((1 << CELL_BITS) - 1);
}

static bool saveRequested = false;
static uint16_t framesSinceSave = 0;

static void saveNow() {
    SaveData d = {};
    d.flags = (altMode ? FLAG_ALT : 0) | (swapAB ? FLAG_SWAP : 0) | (soundOn() ? 0 : FLAG_MUTE) | (musicOn() ? 0 : FLAG_NO_MUSIC);
    d.challenge = currentChallenge;
    d.cursorX = cursorX;
    d.cursorY = cursorY;
    for (int i = 0; i < MAX_CHALLENGES; i++) {
        d.records[i] = records[i];
    }
    for (int i = 0; i < CELLS; i++) {
        const Entity *e = getEntityAt(i % MAP_TILES_WIDTH, LOADING_BAY_ROWS + i / MAP_TILES_WIDTH);
        if (e) {
            putCell(d.machines, i, e->type << 2 | (e->direction & 3));
        }
    }
    save::store(SAVE_MAGIC, SAVE_VERSION, d);
    gameDirty = false;
    saveRequested = false;
    framesSinceSave = 0;
}

// The save itself, in flash; nullptr if there is none.
static const SaveData *saved() {
    return (const SaveData *)save::read(SAVE_MAGIC, SAVE_VERSION, sizeof(SaveData));
}

bool loadGame() {
    const SaveData *d = saved();
    if (!d) {
        return false;
    }
    altMode = d->flags & FLAG_ALT;
    swapAB = d->flags & FLAG_SWAP;
    setSoundOn(!(d->flags & FLAG_MUTE));
    setMusicOn(!(d->flags & FLAG_NO_MUSIC));
    for (int i = 0; i < MAX_CHALLENGES; i++) {
        records[i] = d->records[i];
    }
    return true;
}

uint8_t savedChallenge() {
    const SaveData *d = saved();
    return d && d->challenge < challengeCount ? d->challenge : CHALLENGE_NONE;
}

void openChallenge(uint8_t index) {
    gameOpen(index);
    initUi();
    gameDirty = false;
    if (savedChallenge() != index) {
        return;
    }
    const SaveData *d = saved();
    for (int i = 0; i < CELLS; i++) {
        int x = i % MAP_TILES_WIDTH, y = LOADING_BAY_ROWS + i / MAP_TILES_WIDTH;
        uint8_t m = getCell(d->machines, i);
        if (m >> 2 != ENTITY_RAMP && isRowOwned(y)) {
            placeEntity(x, y, m >> 2, m & 3); // nothing for a type there is not
        }
    }
    if (d->cursorX < MAP_TILES_WIDTH && isRowOwned(d->cursorY)) {
        cursorX = d->cursorX;
        cursorY = d->cursorY;
        scrollToRow(cursorY);
        mapScrollY = mapOffset * GRID_SIZE; // no scrolling in from the top
    }
}

void updateSave() {
    if (currentChallenge == CHALLENGE_NONE) {
        return; // the plot still shows the title's mine
    }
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
