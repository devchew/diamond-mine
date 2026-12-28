#pragma once

#include <CHGame.h>
#include "src/sprites/sprites.h"

// The buttons by what they do. By default B builds, buys and picks; A rotates, closes and goes on.
// The menu's Swap A/B turns them round (swapAB, kept in the save). Their pictures follow.
extern bool swapAB;
#define BTN_DO (swapAB ? A_BUTTON : B_BUTTON)   // build, buy, pick in the menu
#define BTN_TURN (swapAB ? B_BUTTON : A_BUTTON) // rotate, close the shop / menu, next message
#define SPR_BTN_PRIMARY (swapAB ? SPR_BUTTON_A : SPR_BUTTON_B)
#define SPR_BTN_SECONDARY (swapAB ? SPR_BUTTON_B : SPR_BUTTON_A)
#define SPR_BTN_W 16 // both pictures are this size
#define SPR_BTN_H 10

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
