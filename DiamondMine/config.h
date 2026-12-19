#pragma once

#include <CHGame.h>
#include "src/sprites/sprites.h"
#include "src/sprites/items.h"
#include "src/sprites/map.h"

// Sprites by type: SPR_TILES[MAP_*], SPR_ITEMS[ITEM_*].
static const uint8_t *const SPR_TILES[] = {SPR_EMPTY, SPR_STONE, SPR_IRON};
static const uint8_t *const SPR_ITEMS[] = {nullptr, SPR_COPPER_ROCK}; // ITEM_STONE: placeholder sprite

// Size of every item sprite.
#define ITEM_W SPR_COPPER_ROCK_W
#define ITEM_H SPR_COPPER_ROCK_H

// Map size in cells. GRID_SIZE is also the size of one cell in pixels.
#define GRID_SIZE 16
#define MAP_MAX_HEIGHT 64
