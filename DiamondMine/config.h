#pragma once

#include <CHGame.h>
#include "src/sprites/sprites.h"
#include "src/sprites/items.h"

// Sprites by type: SPR_ITEMS[ITEM_*]. Tile sprites live in src/map/Map.cpp.
static const uint8_t *const SPR_ITEMS[] = {nullptr, SPR_COPPER_ROCK}; // ITEM_STONE: placeholder sprite

// Size of every item sprite.
#define ITEM_W SPR_COPPER_ROCK_W
#define ITEM_H SPR_COPPER_ROCK_H

// Map size in cells. GRID_SIZE is also the size of one cell in pixels.
#define GRID_SIZE 16
#define MAP_MAX_HEIGHT 24
#define MAP_TILES_WIDTH 8
#define MAP_TILES_HEIGHT_MAX_VISIBLE 7
