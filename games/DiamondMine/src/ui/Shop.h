#pragma once
#include <stdint.h>

// The shop: a full-screen list of machines and land. A tap of START opens it (once shopUnlocked), B buys, A or START closes it.
// The mine keeps working while it is open.
bool shopOpen();
void openShop();
void updateShop(); // reads buttons while shopOpen()
void drawShop();
