#include "EntityProcessor.h"
#include "../map/Map.h"
#include "../sprites/crusher.h"
#include "../sprites/smelter.h"

// itemSlots[0]: the item being processed, its progress counts frames; itemSlots[1]: the result waiting to go out.

struct Processor {
    uint8_t (*recipe)(uint8_t itemType); // the result of an item; ITEM_NONE = not taken
    uint8_t time;                        // frames per item
    uint8_t animTicks;                   // game frames per animation frame while it works
    uint8_t idleFrames, workingFrames;   // how each sprite's frames are split: idle first, then working (Entity.h)
    const uint8_t *sprites[4];           // by direction: the output side faces that way. Left is always right mirrored;
                                         // down is up mirrored if it has the same sprite.
};

#define SMELTER_IDLE_FRAMES 2
#define SMELTER_WORKING_FRAMES 2
#define CRUSHER_IDLE_FRAMES 2
#define CRUSHER_WORKING_FRAMES 2

// Every sprite drawn must have all the frames, or the draw would read past the sprite.
#define HAS_FRAMES(sprite, count) (sprite##_U_FRAMES >= (count) && sprite##_R_FRAMES >= (count))
static_assert(HAS_FRAMES(SPR_SMELTER, SMELTER_IDLE_FRAMES + SMELTER_WORKING_FRAMES) && SPR_SMELTER_D_FRAMES >= SMELTER_IDLE_FRAMES + SMELTER_WORKING_FRAMES, "a smelter sprite has too few frames");
static_assert(HAS_FRAMES(SPR_CRUSHER, CRUSHER_IDLE_FRAMES + CRUSHER_WORKING_FRAMES), "a crusher sprite has too few frames");

static const Processor SMELTER = {
    smeltResult,
    150, // 2.5 s at 60 FPS
    8,   // the glow flickers
    SMELTER_IDLE_FRAMES,
    SMELTER_WORKING_FRAMES,
    {SPR_SMELTER_U[0], SPR_SMELTER_R[0], SPR_SMELTER_D[0], SPR_SMELTER_R[0]},
};

static const Processor CRUSHER = {
    crushResult,
    120, // 2 s at 60 FPS
    5,   // the rollers turn
    CRUSHER_IDLE_FRAMES,
    CRUSHER_WORKING_FRAMES,
    {SPR_CRUSHER_U[0], SPR_CRUSHER_R[0], SPR_CRUSHER_U[0], SPR_CRUSHER_R[0]},
};

static const Processor &processorOf(const Entity &entity) {
    return entity.type == ENTITY_CRUSHER ? CRUSHER : SMELTER;
}

static void entityProcessorInit(Entity &entity) {
    const Processor &p = processorOf(entity);
    const uint8_t d = entity.direction & 3;
    entity.sprite = p.sprites[d];
    entity.flip = d == 3 ? FLIP_H : d == 2 && p.sprites[2] == p.sprites[0] ? FLIP_V : FLIP_NONE;
    entity.idleFrames = p.idleFrames;
    entity.workingFrames = p.workingFrames;
    entity.animTicks = p.animTicks;
    entity.actionName = "Rotate";
    entity.ioDirection = IO_OUT(entity.direction) | IO_IN((entity.direction + 2) & 3); // in at the back, out at the front
}

static void entityProcessorUpdate(Entity &entity) {
    ItemSlot &in = entity.itemSlots[0];
    ItemSlot &out = entity.itemSlots[1];
    entity.working = in.itemType != ITEM_NONE;

    if (out.itemType == ITEM_NONE) {
        if (in.itemType == ITEM_NONE) {
            return;
        }
        const Processor &p = processorOf(entity);
        if (++in.progress < p.time) {
            return;
        }
        out.itemType = p.recipe(in.itemType);
        out.quantity = 1;
        out.progress = 0;
        in = ItemSlot{};
    }
    // The result goes out at once, or waits for room (and the next item waits for it).
    if (entityPush(entity, entity.direction, out.itemType)) {
        out = ItemSlot{};
    }
}

static void entityProcessorAction(Entity &entity) {
    entity.direction = (entity.direction + 1) & 3; // rotate clockwise
    entityProcessorInit(entity);                   // update sprite and IO direction
}

// Takes one item at a time, at its back (entityPush has checked the side), if its recipe has a use for it.
static bool entityProcessorAccept(Entity &entity, uint8_t itemType, uint8_t fromSide) {
    if (entity.itemSlots[0].itemType != ITEM_NONE || processorOf(entity).recipe(itemType) == ITEM_NONE) {
        return false;
    }
    entity.itemSlots[0].itemType = itemType;
    entity.itemSlots[0].quantity = 1;
    entity.itemSlots[0].progress = 0;
    return true;
}

// Alt mode: the progress bar, and the dot while the finished item cannot go out.
static void entityProcessorOverlay(Entity &entity) {
    const ItemSlot &in = entity.itemSlots[0];
    if (in.itemType != ITEM_NONE) {
        entityDrawProgress(entity, in.progress, processorOf(entity).time);
    }
    if (entity.itemSlots[1].itemType != ITEM_NONE) {
        entityDrawBlocked(entity);
    }
}

const EntityBehavior entitySmelterBehavior = {
    .init = entityProcessorInit,
    .update = entityProcessorUpdate,
    .draw = entityDrawSprite,
    .action = entityProcessorAction,
    .onDestroy = nullptr,
    .accept = entityProcessorAccept,
    .drawOverlay = entityProcessorOverlay,
};

// The same code: processorOf tells them apart.
const EntityBehavior entityCrusherBehavior = {
    .init = entityProcessorInit,
    .update = entityProcessorUpdate,
    .draw = entityDrawSprite,
    .action = entityProcessorAction,
    .onDestroy = nullptr,
    .accept = entityProcessorAccept,
    .drawOverlay = entityProcessorOverlay,
};
