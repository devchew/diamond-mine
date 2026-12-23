#pragma once
#include <stdint.h>

// The shop: a full-screen list of machines and land. START opens it (once shopUnlocked), B or START closes it.
// The game waits while it is open.
bool shopOpen();
void openShop();
void updateShop(); // reads buttons while shopOpen()
void drawShop();
