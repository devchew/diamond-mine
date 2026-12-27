#pragma once
#include "Entity.h"

extern const EntityBehavior entityConveyorBehavior;

// Game frames per frame of the belt animation, so the pattern moves with the items (see beltSpeed()).
uint8_t conveyorAnimTicks();
