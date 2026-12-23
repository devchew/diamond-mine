#include "Map.h"
#include "../sprites/map.h"
#include "../sprites/loading_bay.h"

// Size of the loading bay in cells.
#define LOADING_BAY_W (SPR_LOADING_BAY_W / GRID_SIZE)
#define LOADING_BAY_H (SPR_LOADING_BAY_H / GRID_SIZE)

// Sprite per tile type, indexed by MAP_*.
static const uint8_t *const SPR_TILES[MAP_TILE_COUNT] = {
    SPR_EMPTY, // MAP_EMPTY
    SPR_STONE, // MAP_STONE
    SPR_IRON,  // MAP_IRON
    nullptr,   // MAP_BAY: drawn as one sprite, see drawLoadingBay
    nullptr,   // MAP_BAY_DOCK
};

uint8_t base_map[MAP_TILES_WIDTH][MAP_MAX_HEIGHT];
uint8_t currentMapHeight = 16;
uint8_t mapOffset = 0;
int16_t mapScrollY = 0;

// Each frame the view covers 1/SCROLL_EASE of the way left (at least 1 px): fast at first, then easing in.
#define SCROLL_EASE 4

void initMap() {
    for (int i = 0; i < MAP_TILES_WIDTH; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            base_map[i][j] = MAP_EMPTY;
        }
    }
    // Place some stones and iron randomly
    base_map[3][3] = MAP_STONE;
    base_map[5][5] = MAP_IRON;
    base_map[7][2] = MAP_STONE;
    base_map[3][10] = MAP_IRON;

    for (int i = 0; i < LOADING_BAY_W; i++) {
        for (int j = 0; j < LOADING_BAY_H; j++) {
            bool dock = j == LOADING_BAY_H - 1 && i >= LOADING_BAY_DOCK_FIRST && i < LOADING_BAY_DOCK_FIRST + LOADING_BAY_DOCK_COUNT;
            base_map[LOADING_BAY_X + i][LOADING_BAY_Y + j] = dock ? MAP_BAY_DOCK : MAP_BAY;
        }
    }
}

static void drawLoadingBay() {
    if (!isRowVisible(LOADING_BAY_Y) && !isRowVisible(LOADING_BAY_Y + LOADING_BAY_H - 1)) {
        return; // off screen
    }
    gfx_blit(SPR_LOADING_BAY, LOADING_BAY_X * GRID_SIZE, mapScreenY(LOADING_BAY_Y), SPR_LOADING_BAY_W, SPR_LOADING_BAY_H, -1);
}

void updateMap() {
    int target = mapOffset * GRID_SIZE;
    int diff = target - mapScrollY;
    if (diff == 0) {
        return;
    }
    int step = diff / SCROLL_EASE;
    if (step == 0) {
        step = diff > 0 ? 1 : -1;
    }
    mapScrollY += step;
}

void drawMap() {
    // Only the rows on screen; while scrolling the top and bottom ones are cut, so clip to the map area.
    gfx_setClip(0, 0, MAP_TILES_WIDTH * GRID_SIZE, MAP_TILES_HEIGHT_MAX_VISIBLE * GRID_SIZE);
    int firstRow = mapScrollY / GRID_SIZE;
    int lastRow = (mapScrollY + MAP_TILES_HEIGHT_MAX_VISIBLE * GRID_SIZE - 1) / GRID_SIZE;
    if (lastRow >= MAP_MAX_HEIGHT) {
        lastRow = MAP_MAX_HEIGHT - 1;
    }
    for (int i = 0; i < MAP_TILES_WIDTH; i++) {
        for (int j = firstRow; j <= lastRow; j++) {
            const uint8_t *sprite = SPR_TILES[base_map[i][j]];
            if (sprite) {
                gfx_blit(sprite, i * GRID_SIZE, mapScreenY(j), GRID_SIZE, GRID_SIZE, -1);
            }
        }
    }
    drawLoadingBay();
    gfx_resetClip();
}

void scrollToRow(uint8_t y) {
    int offset = mapOffset;
    if (y < offset + SCROLL_MARGIN) {
        offset = y - SCROLL_MARGIN;
    } else if (y >= offset + MAP_TILES_HEIGHT_MAX_VISIBLE - SCROLL_MARGIN) {
        offset = y - MAP_TILES_HEIGHT_MAX_VISIBLE + SCROLL_MARGIN + 1;
    }
    // Never past the top or the bottom of the map: at its edges the margin disappears.
    int maxOffset = currentMapHeight - MAP_TILES_HEIGHT_MAX_VISIBLE;
    if (offset > maxOffset) {
        offset = maxOffset;
    }
    if (offset < 0) {
        offset = 0;
    }
    mapOffset = offset;
}

uint8_t getTileAt(int x, int y) {
    if (x >= 0 && x < MAP_TILES_WIDTH && y >= 0 && y < MAP_MAX_HEIGHT) {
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
    case MAP_BAY:
    case MAP_BAY_DOCK:
        return "Loading Bay";
    default:
        return "Unknown";
    }
}
