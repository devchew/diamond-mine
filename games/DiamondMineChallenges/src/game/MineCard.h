#pragma once
#include <stdint.h>
#include "Game.h"

// Finished mines on the SD card, each a file of its own: DMINE/WW-NNNNN.TXT, the number of the challenge and of the
// mine. The card is an extra: without one the game only does not keep them. Files are never changed or deleted.
//
// The card can be used only while no frame goes out, so these ask for something, and updateCard does it.

enum class CardState : uint8_t {
    None,     // nothing was asked for
    Busy,     // asked for, not done yet
    Ok,
    Known,    // not saved: it is on the card already
    NoCard,
    NoFormat, // not FAT16 or FAT32
    Full,
    Damaged,  // the file is not a mine
    Failed,
};
extern CardState cardState; // of what was asked for last

// Saves the mine on the plot with gameResult(), unless it is the one last saved or loaded. Ok: as cardNumber.
void cardSaveMine();
extern uint32_t cardNumber;

// A page of the mines saved for a challenge, the newest first, starting with the `first` newest.
#define CARD_ROWS 5
struct CardRow {
    uint32_t number;
    Record result; // time 0 = the file is damaged
};
extern CardRow cardRows[CARD_ROWS];
extern uint16_t cardCount; // of all mines of the challenge
void cardListMines(uint8_t index, uint16_t first);

// Puts a mine from the card on the plot, to look at and to run (`watching`): it sets no records and is not saved.
void cardOpenMine(uint8_t index, uint32_t number);
// Then either back to the mine the player was working on, or on with this one in its place.
void watchLeave();
void watchKeep();

// Once a frame, between gfx_wait() and the next flush, after updateSave.
void updateCard();
