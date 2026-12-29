#pragma once
#include <stdint.h>

// Story messages: a box over the game, one at a time, closed with A. The game waits while one is open.
// The text has its own line breaks ('\n'): at most DIALOG_COLS characters a line and DIALOG_ROWS lines
// (the built-in 5x7 font in a box of nearly the whole screen).
#define DIALOG_COLS 19
#define DIALOG_ROWS 7
// title and text must stay valid (string literals).
void dialogPush(const char *title, const char *text);
bool dialogActive();
void dialogClear(); // drops every message, e.g. on a new game
void updateDialog(); // reads buttons while dialogActive()
void drawDialog();

// A one-line hint at the top of the map for a moment, e.g. why something cannot be built.
void dialogToast(const char *text);
void drawToast(); // counts down too: call once a frame
