#pragma once
#include <mine/map/Map.h>

// The story's plot of land, and the rocks blown up on it.

#define MAP_START_HEIGHT 6 // rows owned at the start
#define MAP_LAND_STEP 2    // rows added by one land purchase

// The plot as it is at the start: only MAP_START_HEIGHT rows of it are owned.
void initPlot();

// The rocks blown up so far, a bit a cell (y * MAP_TILES_WIDTH + x), for the save.
#define MAP_BLAST_BYTES ((MAP_TILES_WIDTH * MAP_MAX_HEIGHT + 7) / 8)
void mapGetBlasted(uint8_t bits[MAP_BLAST_BYTES]);
// After initPlot: blows those rocks up again.
void mapSetBlasted(const uint8_t bits[MAP_BLAST_BYTES]);
