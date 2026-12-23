#include "EntitySmelter.h"
#include "../map/Map.h"
#include "../sprites/smelter.h"

// itemSlots[0]: the ore being smelted, its progress counts frames; itemSlots[1]: the bar waiting to go out.
#define SMELT_TIME 150 // frames per bar, 2.5 s at 60 FPS

// By direction: the chute it outputs through faces that way, the slot it takes ore by is at the back.
static const uint8_t *const SMELTER_SPRITES[4] = {
    SPR_SMELTER_U,
    SPR_SMELTER_R,
    SPR_SMELTER_D,
    SPR_SMELTER_L,
};

static void entitySmelterInit(Entity &entity) {
    entity.sprite = SMELTER_SPRITES[entity.direction & 3];
    entity.actionName = "Rotate";
    entity.ioDirection = IO_OUT(entity.direction) | IO_IN((entity.direction + 2) & 3); // in at the back, out at the front
}

static void entitySmelterUpdate(Entity &entity) {
    ItemSlot &in = entity.itemSlots[0];
    ItemSlot &out = entity.itemSlots[1];

    if (out.itemType != ITEM_NONE) {
        if (entityPush(entity, entity.direction, out.itemType)) {
            out = ItemSlot{};
        }
        return; // waits until the bar has gone out
    }
    if (in.itemType == ITEM_NONE) {
        return;
    }
    if (++in.progress >= SMELT_TIME) {
        out.itemType = smeltResult(in.itemType);
        out.quantity = 1;
        out.progress = 0;
        in = ItemSlot{};
    }
}

static void entitySmelterAction(Entity &entity) {
    entity.direction = (entity.direction + 1) & 3; // rotate clockwise
    entitySmelterInit(entity);                     // update sprite and IO direction
}

// Takes one ore at a time, at its back (entityPush has checked the side).
static bool entitySmelterAccept(Entity &entity, uint8_t itemType, uint8_t fromSide) {
    if (entity.itemSlots[0].itemType != ITEM_NONE || smeltResult(itemType) == ITEM_NONE) {
        return false;
    }
    entity.itemSlots[0].itemType = itemType;
    entity.itemSlots[0].quantity = 1;
    entity.itemSlots[0].progress = 0;
    return true;
}

// A glowing progress bar while smelting, and the finished bar waiting to go out.
static void entitySmelterOverlay(Entity &entity) {
    int x = entity.x * GRID_SIZE, y = mapScreenY(entity.y);
    const ItemSlot &in = entity.itemSlots[0];
    const ItemSlot &out = entity.itemSlots[1];
    if (in.itemType != ITEM_NONE) {
        int w = in.progress * GRID_SIZE / SMELT_TIME;
        gfx_fillRect(x, y + GRID_SIZE - 2, w, 2, (chgame.frameCount & 8) ? C_GOLD : C_RED);
    }
    if (out.itemType != ITEM_NONE) {
        gfx_blit(SPR_ITEMS[out.itemType], x + (GRID_SIZE - ITEM_W) / 2, y + (GRID_SIZE - ITEM_H) / 2, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
    }
}

const EntityBehavior entitySmelterBehavior = {
    .init = entitySmelterInit,
    .update = entitySmelterUpdate,
    .draw = entityDrawSprite,
    .action = entitySmelterAction,
    .onDestroy = nullptr,
    .accept = entitySmelterAccept,
    .drawOverlay = entitySmelterOverlay,
};
