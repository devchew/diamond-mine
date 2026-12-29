#pragma once

// The title screen: the game's name over a small mine that works by itself, on the game's own map and
// entities (scenes/intro.chgscr is its sketch). START leaves it for the game.

// Puts its own mine on the map and runs it (machinesOn), over whatever was there. `startPrompt`: beside START.
void openTitle(const char *startPrompt);
bool titleOpen();
bool updateTitle(); // once a frame, instead of the game; true: START was pressed, the title is closed
void drawTitle();   // the whole screen, the mine too
