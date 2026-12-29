#pragma once
#include <stdint.h>
#include "../../config.h"

// The challenges: what to deliver, on which plot, and what earns the stars.
struct Challenge {
    const char *name; // up to 14 characters
    uint8_t item;     // ITEM_* to deliver
    uint16_t amount;
    uint8_t rows;     // of the plot, below the loading bay
    const char *plot; // `rows` rows of MAP_TILES_WIDTH, see Challenges.cpp
    uint16_t starCost; // a star for machines worth no more than this, $
    uint16_t starTime; // a star for being done in no more than this, seconds
};

// Records are saved by a challenge's number: add new ones at the end, up to this many in all.
#define MAX_CHALLENGES 24

extern const Challenge CHALLENGES[];
extern const uint8_t challengeCount;
