#pragma once
#include "Entity.h"

extern const EntityBehavior entityConveyorBehavior;

// Game frames per frame of the belt animation, so the pattern moves with the items (see beltSpeed()).
// The idle animation of every entity runs at this pace too. Set by drawEntities, 0 while the machines are off.
extern uint8_t beltAnimTicks;
void updateBeltAnimTicks();
