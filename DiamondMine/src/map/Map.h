#pragma once
#include <stdint.h>
#include "../../config.h"

#define MAP_EMPTY 0
#define MAP_STONE 1
#define MAP_IRON 2
#define MAP_TILE_COUNT 3 // keep = last MAP_* + 1

extern uint8_t base_map[GRID_SIZE][MAP_MAX_HEIGHT];
extern uint8_t currentMapHeight; // Current height of the map in cells

void initMap();
void drawMap();

// Tile at (x, y); MAP_EMPTY outside the map.
uint8_t getTileAt(int x, int y);
uint8_t mapTileColor(uint8_t tileType);
const char *mapTileName(uint8_t tileType);
