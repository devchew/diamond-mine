#include "EntityProcessor.h"
#include "../map/Map.h"
#include "../sprites/crusher.h"
#include "../sprites/smelter.h"

// itemSlots[0]: the item being processed, its progress counts frames; itemSlots[1]: the result waiting to go out.

struct Processor {
    uint8_t (*recipe)(uint8_t itemType); // the result of an item; ITEM_NONE = not taken
    uint8_t time;                         // frames per item
    uint8_t animTicks;                    // game frames per animation frame while it works
    const uint8_t *sprites[4];            // by direction: the output side faces that way
    uint8_t glow[2];                      // the progress bar's colours, it blinks between them
};

static const Processor SMELTER = {
    smeltResult,
    150, // 2.5 s at 60 FPS
    8,   // the glow flickers
    {SPR_SMELTER_U[0], SPR_SMELTER_R[0], SPR_SMELTER_D[0], SPR_SMELTER_L[0]},
    {C_GOLD, C_RED},
};

static const Processor CRUSHER = {
    crushResult,
    120, // 2 s at 60 FPS
    5,   // the rollers turn
    {SPR_CRUSHER_U[0], SPR_CRUSHER_R[0], SPR_CRUSHER_D[0], SPR_CRUSHER_L[0]},
    {C_METAL, C_GREY},
};

static const Processor &processorOf(const Entity &entity) {
    return entity.type == ENTITY_CRUSHER ? CRUSHER : SMELTER;
}

static void entityProcessorInit(Entity &entity) {
    entity.sprite = processorOf(entity).sprites[entity.direction & 3];
    entity.spriteFrames = entity.type == ENTITY_CRUSHER ? SPR_CRUSHER_U_FRAMES : SPR_SMELTER_U_FRAMES;
    entity.actionName = "Rotate";
    entity.ioDirection = IO_OUT(entity.direction) | IO_IN((entity.direction + 2) & 3); // in at the back, out at the front
}

static void entityProcessorUpdate(Entity &entity) {
    ItemSlot &in = entity.itemSlots[0];
    ItemSlot &out = entity.itemSlots[1];
    entity.animTicks = in.itemType != ITEM_NONE ? processorOf(entity).animTicks : 0; // moves only while it works

    if (out.itemType != ITEM_NONE) {
        if (entityPush(entity, entity.direction, out.itemType)) {
            out = ItemSlot{};
        }
        return; // waits until the result has gone out
    }
    if (in.itemType == ITEM_NONE) {
        return;
    }
    const Processor &p = processorOf(entity);
    if (++in.progress >= p.time) {
        out.itemType = p.recipe(in.itemType);
        out.quantity = 1;
        out.progress = 0;
        in = ItemSlot{};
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

// A progress bar while working, and the finished item waiting to go out.
static void entityProcessorOverlay(Entity &entity) {
    const Processor &p = processorOf(entity);
    int x = entity.x * GRID_SIZE, y = mapScreenY(entity.y);
    const ItemSlot &in = entity.itemSlots[0];
    const ItemSlot &out = entity.itemSlots[1];
    if (in.itemType != ITEM_NONE) {
        int w = in.progress * GRID_SIZE / p.time;
        gfx_fillRect(x, y + GRID_SIZE - 2, w, 2, p.glow[(chgame.frameCount >> 3) & 1]);
    }
    if (out.itemType != ITEM_NONE) {
        gfx_blit(SPR_ITEMS[out.itemType], x + (GRID_SIZE - ITEM_W) / 2, y + (GRID_SIZE - ITEM_H) / 2, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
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
