#include "EntityDrill.h"

static void entityDrillInit(Entity &entity) {
    entity.sprite = SPR_DRILL;
}

static void entityDrillUpdate(Entity &entity) {
    // Drill logic: mine the tile under the drill and output the ore.
    // Not implemented yet.
}

const EntityBehavior entityDrillBehavior = {
    .init = entityDrillInit,
    .update = entityDrillUpdate,
    .draw = entityDrawSprite,
    .action = nullptr, // Drill has no action
    .onDestroy = nullptr,
};
