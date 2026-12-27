#include "EntityDrill.h"
#include "../map/Map.h"
#include "../sprites/drill.h"

// itemSlots[0] is the output buffer: one item. While it is empty, its progress counts frames to the next item.
#define DRILL_TIME 120 // frames per item, 2 s at 60 FPS

// Outputs where it points, takes input from the other three sides.
static const uint8_t *const DRILL_SPRITES[4] = {
    SPR_DRILL_U[0],
    SPR_DRILL_R[0],
    SPR_DRILL_D[0],
    SPR_DRILL_L[0],
};
#define DRILL_ANIM_TICKS 10 // the bit turns while it drills; it stands still while its output waits
#define DRILL_IDLE_FRAMES 0 // stands still on its first working frame
#define DRILL_WORKING_FRAMES 2
#define DRILL_FRAMES (DRILL_IDLE_FRAMES + DRILL_WORKING_FRAMES)
static_assert(SPR_DRILL_U_FRAMES >= DRILL_FRAMES && SPR_DRILL_R_FRAMES >= DRILL_FRAMES && SPR_DRILL_D_FRAMES >= DRILL_FRAMES && SPR_DRILL_L_FRAMES >= DRILL_FRAMES,
              "a drill sprite has too few frames");

// drill only outputs in the direction it is facing, so it accepts nothing.
static void entityDrillInit(Entity &entity) {
    entity.sprite = DRILL_SPRITES[entity.direction];
    entity.idleFrames = DRILL_IDLE_FRAMES;
    entity.workingFrames = DRILL_WORKING_FRAMES;
    entity.animTicks = DRILL_ANIM_TICKS;
    entity.actionName = "Rotate";
    entity.ioDirection = IO_OUT(entity.direction);
}

static void entityDrillUpdate(Entity &entity) {
    ItemSlot &out = entity.itemSlots[0];
    entity.working = out.itemType == ITEM_NONE;
    if (out.itemType == ITEM_NONE) {
        // Mines the ore under it (canPlaceEntity puts drills only on ore).
        if (++out.progress >= DRILL_TIME) {
            out.itemType = mapTileOre(getTileAt(entity.x, entity.y));
            out.quantity = 1;
            out.progress = 0;
        } else {
            return;
        }
    }
    // Pushes the item into the entity in front of the drill, at once or as soon as there is room.
    if (entityPush(entity, entity.direction, out.itemType)) {
        out = ItemSlot{};
    }
}

// Alt mode: how far the next item is, or that it waits for room in front.
static void entityDrillOverlay(Entity &entity) {
    const ItemSlot &out = entity.itemSlots[0];
    if (out.itemType != ITEM_NONE) {
        entityDrawBlocked(entity);
    } else {
        entityDrawProgress(entity, out.progress, DRILL_TIME);
    }
}

static void entityDrillAction(Entity &entity) {
    entity.direction = (entity.direction + 1) & 3; // rotate clockwise
    entityDrillInit(entity);                       // update sprite and IO direction
}

const EntityBehavior entityDrillBehavior = {
    .init = entityDrillInit,
    .update = entityDrillUpdate,
    .draw = entityDrawSprite,
    .action = entityDrillAction,
    .onDestroy = nullptr,
    .accept = nullptr,
    .drawOverlay = entityDrillOverlay,
};
