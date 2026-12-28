#pragma once
#include "Entity.h"

// Machines that turn one item into another: an item in at the back, the result out at the front.
// They share the code and differ by recipe, time and sprites (see PROCESSORS in EntityProcessor.cpp).

// Smelter: ore (or crushed ore) -> bars (smeltResult).
extern const EntityBehavior entitySmelterBehavior;
// Crusher: ore that must be crushed before smelting, e.g. silver (crushResult).
extern const EntityBehavior entityCrusherBehavior;
