#pragma once
#include <stdint.h>
#include "../config.h"
#include "../game/Items.h"

#define MAP_EMPTY 0
#define MAP_STONE 1      // rock: nothing can be built on it (mapBlast makes it earth)
#define MAP_IRON 2       // iron ore
#define MAP_BAY 3        // loading bay: nothing can be built on it
#define MAP_BAY_DOCK 4   // loading bay dock: initEntities puts a ramp (ENTITY_RAMP) on each
#define MAP_COAL 5
#define MAP_COPPER 6
#define MAP_DIAMOND 7
#define MAP_SILVER 8     // silver ore: crusher, then smelter
#define MAP_TILE_COUNT 9 // keep = last MAP_* + 1

// The loading bay: one sprite (SPR_LOADING_BAY) with its top-left cell at (LOADING_BAY_X, LOADING_BAY_Y);
// its size in cells comes from the sprite. Its bottom row has docks in columns
// LOADING_BAY_DOCK_FIRST.. (relative to the bay): the orange boxes of the sprite.
#define LOADING_BAY_X 0
#define LOADING_BAY_Y 0
#define LOADING_BAY_ROWS 2 // map rows it takes, from the top: no machine stands there
#define LOADING_BAY_DOCK_FIRST 5
#define LOADING_BAY_DOCK_COUNT 3

extern uint8_t base_map[MAP_TILES_WIDTH][MAP_MAX_HEIGHT];
extern uint8_t currentMapHeight; // rows of the map in use, the loading bay included: the cursor stays in them
extern uint8_t mapOffset;        // first visible map row once scrolling ends (defined in Map.cpp)
extern int16_t mapScrollY;       // scroll in pixels now: slides towards mapOffset * GRID_SIZE in updateMap

// Map row y -> screen y in pixels, after scrolling. May be negative or below the map area.
inline int mapScreenY(int y) {
    return y * GRID_SIZE - mapScrollY;
}
// Whether any part of map row y is on screen (while scrolling, that can be one row more than fits).
inline bool isRowVisible(int y) {
    return y * GRID_SIZE + GRID_SIZE > mapScrollY && y * GRID_SIZE < mapScrollY + MAP_TILES_HEIGHT_MAX_VISIBLE * GRID_SIZE;
}
// Whether row y is a part of the plot.
inline bool isRowOwned(int y) {
    return y >= 0 && y < currentMapHeight;
}
// Rows kept visible between the cursor and the edge of the screen when scrolling.
#define SCROLL_MARGIN 1
// Scrolls as little as possible so row y is on screen, with SCROLL_MARGIN rows around it.
void scrollToRow(uint8_t y);

// The loading bay, and below it a plot of `rows` rows of MAP_TILES_WIDTH (see Challenges.cpp).
void initMap(const char *plot, uint8_t rows);
void updateMap(); // once a frame: moves the view a step towards mapOffset
extern const char *mapFenceSign; // what the fence below the plot says; nullptr (the default) = no sign
void drawMap(uint8_t rows = MAP_TILES_HEIGHT_MAX_VISIBLE); // `rows` of the screen, from the top
// Darkens the full width of the screen from y down, h pixels, as land outside the plot; `fence`: on its top edge.
void drawLockedLand(int y, int h, bool fence);

// Tile at (x, y); MAP_EMPTY outside the map.
uint8_t getTileAt(int x, int y);
const char *mapTileName(uint8_t tileType);
// Item a drill mines from a tile of this type; ITEM_NONE if there is nothing to mine.
uint8_t mapTileOre(uint8_t tileType);

// Blows up the rock at (x, y): it becomes earth. false if there is no rock.
bool mapBlast(int x, int y);
