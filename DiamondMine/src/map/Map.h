#pragma once
#include <stdint.h>
#include "../../config.h"

#define MAP_EMPTY 0
#define MAP_STONE 1
#define MAP_IRON 2
#define MAP_BAY 3        // loading bay: nothing can be built on it
#define MAP_BAY_DOCK 4   // loading bay dock: initEntities puts a ramp (ENTITY_RAMP) on each
#define MAP_TILE_COUNT 5 // keep = last MAP_* + 1

// The loading bay: one sprite (SPR_LOADING_BAY) with its top-left cell at (LOADING_BAY_X, LOADING_BAY_Y);
// its size in cells comes from the sprite. Its bottom row has docks in columns
// LOADING_BAY_DOCK_FIRST.. (relative to the bay): the orange boxes of the sprite.
#define LOADING_BAY_X 0
#define LOADING_BAY_Y 0
#define LOADING_BAY_DOCK_FIRST 5
#define LOADING_BAY_DOCK_COUNT 3

extern uint8_t base_map[MAP_TILES_WIDTH][MAP_MAX_HEIGHT];
extern uint8_t currentMapHeight; // Current height of the map in cells
extern uint8_t mapOffset;        // first visible map row (defined in Map.cpp)

// Map row y -> screen y in pixels, after scrolling by mapOffset. May be negative or below the map area.
inline int mapScreenY(int y) {
    return (y - (int)mapOffset) * GRID_SIZE;
}
// Whether map row y is on screen.
inline bool isRowVisible(int y) {
    return y >= mapOffset && y < mapOffset + MAP_TILES_HEIGHT_MAX_VISIBLE;
}
// Rows kept visible between the cursor and the edge of the screen when scrolling.
#define SCROLL_MARGIN 1
// Scrolls as little as possible so row y is on screen, with SCROLL_MARGIN rows around it.
void scrollToRow(uint8_t y);

void initMap();
void drawMap();

// Tile at (x, y); MAP_EMPTY outside the map.
uint8_t getTileAt(int x, int y);
uint8_t mapTileColor(uint8_t tileType);
const char *mapTileName(uint8_t tileType);
