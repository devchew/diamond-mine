#include "Map.h"
#include "../sprites/map.h"
#include "../sprites/loading_bay.h"

// Size of the loading bay in cells.
#define LOADING_BAY_W (SPR_LOADING_BAY_W / GRID_SIZE)
#define LOADING_BAY_H (SPR_LOADING_BAY_H / GRID_SIZE)
static_assert(LOADING_BAY_Y + LOADING_BAY_H == LOADING_BAY_ROWS, "LOADING_BAY_ROWS follows the sprite");

// Sprite per tile type, indexed by MAP_*.
static const uint8_t *const SPR_TILES[MAP_TILE_COUNT] = {
    SPR_EMPTY,           // MAP_EMPTY
    SPR_STONE,           // MAP_STONE
    SPR_IRON,            // MAP_IRON
    nullptr,             // MAP_BAY: drawn as one sprite, see drawLoadingBay
    nullptr,             // MAP_BAY_DOCK
    SPR_DEPOSIT_COAL,    // MAP_COAL
    SPR_DEPOSIT_COPPER,  // MAP_COPPER
    SPR_DEPOSIT_DIAMOND, // MAP_DIAMOND
    SPR_DEPOSIT_SILVER,  // MAP_SILVER
};

// The plot, top to bottom, one row of MAP_TILES_WIDTH a line. The loading bay's rows are left
// empty here: initMap puts it in. Poorer ore near the top, the diamonds at the far end.
//   . earth   s stone   c coal   i iron ore   p copper ore   v silver ore   d diamonds
static const char PLOT[MAP_MAX_HEIGHT][MAP_TILES_WIDTH + 1] = {
    "........", //  0 loading bay
    "........", //  1 loading bay (docks)
    "........", //  2
    ".c....c.", //  3
    "......s.", //  4
    "..c..i..", //  5   end of the starting plot (MAP_START_HEIGHT)
    ".s....c.", //  6
    ".i.....p", //  7   first copper
    "....i...", //  8
    ".p....s.", //  9
    "..s.p...", // 10
    ".i....i.", // 11
    "....s...", // 12
    ".p..i..s", // 13
    "..c...p.", // 14
    "s....i..", // 15
    ".p.s....", // 16
    "...i..v.", // 17   first silver
    ".s....s.", // 18
    "..v.i...", // 19
    ".v....s.", // 20
    "...s..v.", // 21
    ".d....s.", // 22
    "...d..d.", // 23
};

uint8_t base_map[MAP_TILES_WIDTH][MAP_MAX_HEIGHT];
uint8_t currentMapHeight = MAP_START_HEIGHT;
uint8_t mapOffset = 0;
int16_t mapScrollY = 0;

// Each frame the view covers 1/SCROLL_EASE of the way left (at least 1 px): fast at first, then easing in.
#define SCROLL_EASE 4

static uint8_t plotTile(char c) {
    switch (c) {
    case 's':
        return MAP_STONE;
    case 'c':
        return MAP_COAL;
    case 'i':
        return MAP_IRON;
    case 'p':
        return MAP_COPPER;
    case 'd':
        return MAP_DIAMOND;
    case 'v':
        return MAP_SILVER;
    default:
        return MAP_EMPTY;
    }
}

void initMap() {
    currentMapHeight = MAP_START_HEIGHT;
    mapOffset = 0;
    mapScrollY = 0;
    for (int i = 0; i < MAP_TILES_WIDTH; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            base_map[i][j] = plotTile(PLOT[j][i]);
        }
    }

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

void drawLockedLand(int y, int h, bool fence) {
    gfx_dither(0, y, MAP_TILES_WIDTH * GRID_SIZE, h, C_SLATE, 0);
    if (fence) {
        for (int x = 0; x < MAP_TILES_WIDTH * GRID_SIZE; x += 4) {
            gfx_hline(x, y, 2, C_GOLD);
        }
    }
}

// Land not bought yet: plain earth (its ore stays hidden), darkened, with a fence on its top edge.
static void drawLockedRow(int j) {
    int y = mapScreenY(j);
    for (int i = 0; i < MAP_TILES_WIDTH; i++) {
        gfx_blit(SPR_EMPTY, i * GRID_SIZE, y, GRID_SIZE, GRID_SIZE, -1);
    }
    drawLockedLand(y, GRID_SIZE, j == currentMapHeight);
    if (j == currentMapHeight) {
        const char *sign = "LAND FOR SALE";
        int w = gfx_textWidth(sign);
        int sx = (MAP_TILES_WIDTH * GRID_SIZE - w) / 2;
        gfx_fillRect(sx - 2, y + 4, w + 4, 9, C_DARK_EARTH);
        gfx_text(sx, y + 10, sign, C_GOLD);
    }
}

void drawMap(uint8_t rows) {
    // Only the rows on screen; while scrolling the top and bottom ones are cut, so clip to the map area.
    gfx_setClip(0, 0, MAP_TILES_WIDTH * GRID_SIZE, rows * GRID_SIZE);
    int firstRow = mapScrollY / GRID_SIZE;
    int lastRow = (mapScrollY + rows * GRID_SIZE - 1) / GRID_SIZE;
    if (lastRow >= MAP_MAX_HEIGHT) {
        lastRow = MAP_MAX_HEIGHT - 1;
    }
    for (int j = firstRow; j <= lastRow; j++) {
        if (!isRowOwned(j)) {
            drawLockedRow(j);
            continue;
        }
        for (int i = 0; i < MAP_TILES_WIDTH; i++) {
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
    } else if (y >= offset + MAP_ROWS_ON_SCREEN - SCROLL_MARGIN) {
        offset = y - MAP_ROWS_ON_SCREEN + SCROLL_MARGIN + 1;
    }
    // Never past the top, nor more than one row (the land for sale) past the plot: at its edges the margin disappears.
    int bottom = currentMapHeight < MAP_MAX_HEIGHT ? currentMapHeight + 1 : MAP_MAX_HEIGHT;
    int maxOffset = bottom - MAP_ROWS_ON_SCREEN;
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

const char *mapTileName(uint8_t tileType) {
    switch (tileType) {
    case MAP_EMPTY:
        return "Earth";
    case MAP_STONE:
        return "Stone";
    case MAP_IRON:
        return "Iron ore";
    case MAP_COAL:
        return "Coal";
    case MAP_COPPER:
        return "Copper ore";
    case MAP_DIAMOND:
        return "Diamonds";
    case MAP_SILVER:
        return "Silver ore";
    case MAP_BAY:
    case MAP_BAY_DOCK:
        return "Loading Bay";
    default:
        return "Unknown";
    }
}

bool mapBlast(int x, int y) {
    if (getTileAt(x, y) != MAP_STONE) {
        return false;
    }
    base_map[x][y] = MAP_EMPTY;
    return true;
}

// A rock of the plot that is earth now has been blown up.
void mapGetBlasted(uint8_t bits[MAP_BLAST_BYTES]) {
    for (int i = 0; i < MAP_BLAST_BYTES; i++) {
        bits[i] = 0;
    }
    for (int y = 0; y < MAP_MAX_HEIGHT; y++) {
        for (int x = 0; x < MAP_TILES_WIDTH; x++) {
            if (plotTile(PLOT[y][x]) == MAP_STONE && base_map[x][y] != MAP_STONE) {
                int i = y * MAP_TILES_WIDTH + x;
                bits[i / 8] |= 1 << (i % 8);
            }
        }
    }
}

void mapSetBlasted(const uint8_t bits[MAP_BLAST_BYTES]) {
    for (int y = 0; y < MAP_MAX_HEIGHT; y++) {
        for (int x = 0; x < MAP_TILES_WIDTH; x++) {
            int i = y * MAP_TILES_WIDTH + x;
            if (bits[i / 8] & (1 << (i % 8))) {
                mapBlast(x, y);
            }
        }
    }
}

uint8_t mapTileOre(uint8_t tileType) {
    switch (tileType) {
    case MAP_COAL:
        return ITEM_COAL;
    case MAP_IRON:
        return ITEM_IRON_ORE;
    case MAP_COPPER:
        return ITEM_COPPER_ORE;
    case MAP_DIAMOND:
        return ITEM_DIAMOND;
    case MAP_SILVER:
        return ITEM_SILVER_ORE;
    default:
        return ITEM_NONE;
    }
}
