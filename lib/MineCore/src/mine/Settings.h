#pragma once

// The player's settings (the menu changes them); the game keeps them in its save. Sound and music: game/Sounds.h.

// Alt mode: machines show their progress and a stuck output.
extern bool altMode;
// A and B change places, see config.h.
extern bool swapAB;

// Something worth saving has changed since the last save: a setting, a machine. The game clears it.
extern bool gameDirty;
