#pragma once
#include <stdint.h>
#include <mine/config.h>

void initUi();
void updateUi(); // reads buttons: cursor, placing / removing entities, entity choice; or the open dialog / shop
bool uiPaused(); // a dialog or the shop is open: the game waits
void drawUi();   // drawn last, over the map and entities: cursor, money, bottom bar, dialog, shop
