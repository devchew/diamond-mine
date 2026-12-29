#pragma once
#include <stdint.h>
#include "Game.h"

// A finished mine as a text file: what stands where, and what it reached. The format is in CONTRIBUTING.md.
#define MINE_FILE_MAX 512 // bytes, one block of the card

// The mine on the plot and its result `r` as text, not ended by a 0. Returns its length.
uint16_t mineToText(char text[MINE_FILE_MAX], const Record &r);

// Reads a mine of CHALLENGES[index]; the player may have edited it. The cost in `r` is counted from the machines,
// the time is what the text says. false if the text is not such a mine.
// `build`: also puts the machines on the plot, right after gameOpen(index); false, too, if one cannot stand there.
bool mineFromText(const char *text, uint32_t size, uint8_t index, Record &r, bool build);

// The same for the same machines on the plot of the same challenge; never 0.
uint32_t mineHash();
