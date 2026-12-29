#pragma once
#include <stdint.h>
#include "../map/Map.h"

// Every machine on the map as it goes into a save: each cell below the loading bay, row by row, in CELL_BITS
// bits: ENTITY_* << 2 | direction, 0 = nothing there. So a full plot takes no more than an empty one. The ramps
// are not saved: initEntities puts them back. Changing this makes the saves of every game unreadable.
#define CELL_BITS 5
#define CELLS (MAP_TILES_WIDTH * (MAP_MAX_HEIGHT - LOADING_BAY_ROWS))
#define MACHINE_BYTES ((CELLS * CELL_BITS + 7) / 8)

void packMachines(uint8_t bytes[MACHINE_BYTES]); // `bytes` must be all 0
// After the map and initEntities: places them, those within the plot.
void unpackMachines(const uint8_t bytes[MACHINE_BYTES]);
