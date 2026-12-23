#pragma once

#include <CHGame.h>
#include "src/sprites/sprites.h"

// Palette indices of sprites/diamond-mine.hex (the CHGame colour names, WHITE, GOLD ..., are for another palette).
#define C_BLACK 0
#define C_WHITE 1
#define C_SLATE 2
#define C_STONE 3
#define C_GREY 4
#define C_METAL 5
#define C_DARK_EARTH 6
#define C_EARTH 7
#define C_RUST 8
#define C_GOLD 9
#define C_RED 10
#define C_GREEN 11
#define C_DIAMOND 12
#define C_BLUE 13
#define C_DARK_BLUE 14

// Map size in cells. GRID_SIZE is also the size of one cell in pixels.
#define GRID_SIZE 16
#define MAP_MAX_HEIGHT 24
#define MAP_TILES_WIDTH 8
#define MAP_TILES_HEIGHT_MAX_VISIBLE 7
// Rows not hidden by the hotbar: the view scrolls so the cursor stays in these.
#define MAP_ROWS_ON_SCREEN 6
