#pragma once
#include "Entity.h"

// Items delivered to the loading bay so far, by ITEM_*. Ramps add to it.
extern uint16_t loadingBayItems[ITEM_TYPE_COUNT];

extern const EntityBehavior entityRampBehavior;
