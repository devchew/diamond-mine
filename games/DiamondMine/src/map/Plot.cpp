#include "Plot.h"

// Top to bottom, one row of MAP_TILES_WIDTH a line, by its row on the map: the loading bay takes rows 0 and 1.
// Poorer ore near the top, the diamonds at the far end.
//   . earth   s stone   c coal   i iron ore   p copper ore   v silver ore   d diamonds
static const char PLOT[] =
    "........" //  2
    ".c....c." //  3
    "......s." //  4
    "..c..i.." //  5   end of the starting plot (MAP_START_HEIGHT)
    ".s....c." //  6
    ".i.....p" //  7   first copper
    "....i..." //  8
    ".p....s." //  9
    "..s.p..." // 10
    ".i....i." // 11
    "....s..." // 12
    ".p..i..s" // 13
    "..c...p." // 14
    "s....i.." // 15
    ".p.s...." // 16
    "...i..v." // 17   first silver
    ".s....s." // 18
    "..v.i..." // 19
    ".v....s." // 20
    "...s..v." // 21
    ".d....s." // 22
    "...d..d."; // 23
static_assert(sizeof(PLOT) - 1 == MAP_TILES_WIDTH * (MAP_MAX_HEIGHT - LOADING_BAY_ROWS), "the plot fills the map");

void initPlot() {
    initMap(PLOT, MAP_MAX_HEIGHT - LOADING_BAY_ROWS);
    currentMapHeight = MAP_START_HEIGHT; // the rest is for sale
    mapFenceSign = "LAND FOR SALE";
}

// A rock of the plot that is earth now has been blown up.
void mapGetBlasted(uint8_t bits[MAP_BLAST_BYTES]) {
    for (int i = 0; i < MAP_BLAST_BYTES; i++) {
        bits[i] = 0;
    }
    for (int y = 0; y < MAP_MAX_HEIGHT; y++) {
        for (int x = 0; x < MAP_TILES_WIDTH; x++) {
            if (y >= LOADING_BAY_ROWS && PLOT[(y - LOADING_BAY_ROWS) * MAP_TILES_WIDTH + x] == 's' && base_map[x][y] != MAP_STONE) {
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
