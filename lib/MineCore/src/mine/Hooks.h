#pragma once
#include <stdint.h>

// What the core asks of the game: each game that uses MineCore defines these.

// An item has reached the loading bay (called by the ramps).
void gameDeliver(uint8_t itemType);

// Progress a frame of items on belts, ramps and splitters: 256 = a cell.
uint8_t beltSpeed();

// Builds a machine at (x, y), in place of what is there, or takes one down: the game's own rules and prices.
// gameBuild says why not in a toast.
bool gameBuild(int x, int y, uint8_t entityType);
void gameDemolish(int x, int y);
