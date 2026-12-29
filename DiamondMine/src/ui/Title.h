#pragma once

// The title screen: the game's name over a small mine that works by itself, on the game's own map and
// entities (scenes/intro.chgscr is its sketch). START leaves it for the list of challenges.

// Puts its own mine on the map: only at start-up, before a challenge is opened.
void openTitle();
bool titleOpen();
void updateTitle(); // once a frame, instead of updateUi
void drawTitle();   // the whole screen, the mine too
