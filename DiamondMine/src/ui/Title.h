#pragma once

// The title screen: the game's name over a small mine that works by itself, on the game's own map and
// entities (scenes/intro.chgscr is its sketch). START leaves it for the game (startGame).

// `hasSave`: there is a game to go on with. Overwrites the map and the entities.
void openTitle(bool hasSave);
bool titleOpen();
void updateTitle(); // once a frame, instead of updateUi
void drawTitle();   // the whole screen, the mine too
