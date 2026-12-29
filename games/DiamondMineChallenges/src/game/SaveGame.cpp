#include "SaveGame.h"
#include "Game.h"
#include <mine/game/Sounds.h>
#include <mine/map/Map.h>
#include <mine/entities/Entity.h>
#include <mine/game/SavedMachines.h>
#include <mine/ui/Builder.h>
#include "../ui/Ui.h"

// Our records among the ones of every game ever on the console; bump the version when SaveData changes.
static const uint32_t SAVE_MAGIC = save::magic("DMCH");
#define SAVE_VERSION 1 // a save of another version is not read: the records start anew

// Autosave at most this often while something changes: each save wears the flash a little.
#define AUTOSAVE_FRAMES (30 * 60) // 1 min: updateSave runs with the drawing, 30 times a second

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
    packMachines(d.machines);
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
    unpackMachines(d->machines);
    if (d->cursorX < MAP_TILES_WIDTH && isRowOwned(d->cursorY)) {
        cursorX = d->cursorX;
        cursorY = d->cursorY;
        scrollToRow(cursorY);
        mapScrollY = mapOffset * GRID_SIZE; // no scrolling in from the top
    }
}

void updateSave() {
    if (currentChallenge == CHALLENGE_NONE || watching) {
        return; // the plot still shows the title's mine, or one from the card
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
