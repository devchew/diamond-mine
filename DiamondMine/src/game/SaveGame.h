#pragma once
#include <stdint.h>

// Saving the game in flash (CHGame's save::, one record of at most 244 bytes): the progress (GameState)
// and every machine the player built, with the way it faces. Items on belts and in machines are not
// kept: they start empty after a load.

// At start-up, after initMap, initEntities and initUi: puts the saved game back. false if there is none
// (then start a new one with initGame).
bool loadGame();

// Once a frame, between gfx_wait() and the next flush (flash is written through CHGfx's scratch buffer):
// saves when a save was asked for, or every so often while the game changes (gameDirty).
void updateSave();

// Save at the next updateSave, e.g. when the shop closes.
void requestSave();
// Save at the next updateSave, changed or not (the menu's Save game).
void saveGameNow();

// Forgets the game: the plot, the machines and the progress start over, with the intro, and the save follows.
void newGame();
