#pragma once
#include <stdint.h>
#include "../../config.h"

// Bits the full-screen pages (the challenges, the summary, the menu) share.

// In the built-in 5x7 font: y = the top of the glyphs.
void bigText(int x, int y, const char *s, uint8_t c);
// 7x7; gold if `on`, else an empty dark one.
void drawStar(int x, int y, bool on);
// The background with a title on top.
void drawPage(const char *title);
// The bar at the bottom: what the two buttons do. nullptr = nothing.
void drawPageButtons(const char *primary, const char *secondary);
