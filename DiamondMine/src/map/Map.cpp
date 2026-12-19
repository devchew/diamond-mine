#include "Map.h"
#include "../sprites/map.h"

// Sprite per tile type, indexed by MAP_*.
static const uint8_t *const SPR_TILES[MAP_TILE_COUNT] = {
    SPR_EMPTY, // MAP_EMPTY
    SPR_STONE, // MAP_STONE
    SPR_IRON,  // MAP_IRON
};

uint8_t base_map[GRID_SIZE][MAP_MAX_HEIGHT];
uint8_t currentMapHeight = 7;

void initMap() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            base_map[i][j] = MAP_EMPTY;
        }
    }
    // Place some stones and iron randomly
    base_map[3][3] = MAP_STONE;
    base_map[5][5] = MAP_IRON;
    base_map[7][2] = MAP_STONE;
    base_map[10][10] = MAP_IRON;
}

void drawMap() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            gfx_blit(SPR_TILES[base_map[i][j]], i * GRID_SIZE, j * GRID_SIZE, GRID_SIZE, GRID_SIZE, -1);
        }
    }
}

uint8_t getTileAt(int x, int y) {
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        return base_map[x][y];
    }
    return MAP_EMPTY;
}

uint8_t mapTileColor(uint8_t tileType) {
    switch (tileType) {
    case MAP_EMPTY:
        return FELT; // Color for empty space
    case MAP_STONE:
        return NAVY; // Color for stone
    case MAP_IRON:
        return SILVER; // Color for iron
    default:
        return FELT; // Default color
    }
}

const char *mapTileName(uint8_t tileType) {
    switch (tileType) {
    case MAP_EMPTY:
        return "Empty";
    case MAP_STONE:
        return "Stone";
    case MAP_IRON:
        return "Iron";
    default:
        return "Unknown";
    }
}
