#include "EntityDrill.h"

// itemSlots[0] is the output buffer: one item. While it is empty, its progress counts frames to the next item.
#define DRILL_TIME 120 // frames per item, 2 s at 60 FPS

static void entityDrillInit(Entity &entity) {
    entity.sprite = SPR_DRILL;
    entity.ioDirection = IO_OUT(0) | IO_OUT(1) | IO_OUT(2) | IO_OUT(3); // outputs everywhere, takes nothing
}

static void entityDrillUpdate(Entity &entity) {
    ItemSlot &out = entity.itemSlots[0];
    if (out.itemType == ITEM_NONE) {
        // Not checking the ore under the drill yet: it always mines stone.
        if (++out.progress >= DRILL_TIME) {
            out.itemType = ITEM_STONE;
            out.quantity = 1;
            out.progress = 0;
        }
        return;
    }
    // Full: offer it to every side, starting from the drill's direction.
    for (uint8_t i = 0; i < 4; i++) {
        if (entityPush(entity, (entity.direction + i) & 3, out.itemType)) {
            out = ItemSlot{};
            return;
        }
    }
}

const EntityBehavior entityDrillBehavior = {
    .init = entityDrillInit,
    .update = entityDrillUpdate,
    .draw = entityDrawSprite,
    .action = nullptr, // Drill has no action
    .onDestroy = nullptr,
    .accept = nullptr,
    .drawOverlay = nullptr,
};
