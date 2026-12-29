#pragma once
#include <stdint.h>

// Saving in flash (CHGame's save::, one record of at most 244 bytes): the settings, the records of every
// challenge, and the mine of the challenge opened last, without the items in it.

// At start-up: the settings and the records. false if there is no save.
bool loadGame();

// The challenge the save holds a mine for, CHALLENGE_NONE if there is none.
uint8_t savedChallenge();

// Opens the challenge for the design, with the mine that was saved for it, if any.
void openChallenge(uint8_t index);

// Once a frame, between gfx_wait() and the next flush (flash is written through CHGfx's scratch buffer):
// saves when a save was asked for, or every so often while the game changes (gameDirty).
void updateSave();

// Save at the next updateSave, if anything has changed.
void requestSave();
// Save at the next updateSave, changed or not.
void saveGameNow();
