#pragma once

#include <CHGame.h>
#include "src/sprites/sprites.h"

// Sprites by type: SPR_TILES[MAP_*], SPR_MACHINES[ENTITY_* - 1].
static const uint8_t *const SPR_TILES[] = {SPR_EMPTY, SPR_STONE, SPR_IRON};

// Map size in cells. GRID_SIZE is also the size of one cell in pixels.
#define GRID_SIZE 16
#define MAP_MAX_HEIGHT 64
