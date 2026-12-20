#include "EntityCrusher.h"
#include "../map/Map.h"
#include "../sprites/crusher.h"

#define CRUSHER_TIME 200 // frames per item, 2 s at 60 FPS

#define CRUSHER_OUTPUT_ITEM ITEM_STONE // For now, crushing produces stone
#define CRUSHER_INPUT_ITEM ITEM_STONE  // For now, crushing accepts stone as input

static const uint8_t *const CRUSHER_SPRITES[4] = {
    SPR_CRUSHER_U,
    SPR_CRUSHER_R,
    SPR_CRUSHER_D,
    SPR_CRUSHER_L,
};

static void entityCrusherInit(Entity &entity) {
    entity.sprite = CRUSHER_SPRITES[entity.direction];
    entity.actionName = "Rotate";
    entity.ioDirection = IO_OUT(entity.direction) | IO_IN((entity.direction + 2) & 3); // accepts from the opposite side
}

static void entityCrusherUpdate(Entity &entity) {
    ItemSlot &in = entity.itemSlots[0];
    ItemSlot &out = entity.itemSlots[1];

    // Try to push the output item into the entity in front of the drill. If successful, clear the output slot.
    if (entityPush(entity, entity.direction, out.itemType)) {
        out = ItemSlot{};
        return;
    }

    if (in.itemType == ITEM_NONE) {
        return; // no input item
    }

    // Process the input item and produce output
    if (++in.progress >= CRUSHER_TIME) {
        out.itemType = CRUSHER_OUTPUT_ITEM; // For now, crushing produces stone
        out.quantity = 1;
        out.progress = 0;
        in = ItemSlot{}; // Clear the input slot
        return;
    }
}

static void entityCrusherAction(Entity &entity) {
    entity.direction = (entity.direction + 1) & 3; // rotate clockwise
    entityCrusherInit(entity);                     // update sprite and IO direction
}

static bool entityCrusherAccept(Entity &entity, uint8_t itemType, uint8_t fromSide) {
    // if crusher is already processing an item, reject new items
    if (entity.itemSlots[0].itemType != ITEM_NONE) {
        return false;
    }

    // Accept items only from the opposite side of the crusher's direction
    uint8_t expectedInputSide = (entity.direction + 2) & 3;
    if (fromSide != expectedInputSide) {
        return false; // Reject items from the wrong side
    }

    if (itemType != CRUSHER_INPUT_ITEM) {
        return false; // Reject items that are not the expected input
    }

    if (entity.itemSlots[1].itemType != ITEM_NONE) {
        return false; // Reject if the output slot is already occupied
    }

    entity.itemSlots[0].itemType = itemType;
    entity.itemSlots[0].quantity = 1;
    entity.itemSlots[0].progress = 0;

    return true; // Accept the item
}

static void entityCrusherDebugOverlay(Entity &entity) {
    // Draw a simple overlay to indicate the crusher's state
    if (entity.itemSlots[0].itemType != ITEM_NONE) {
        // draw progress bar for input slot
        int progressWidth = (entity.itemSlots[0].progress * GRID_SIZE) / CRUSHER_TIME;
        gfx_fillRect(entity.x * GRID_SIZE, mapScreenY(entity.y) + GRID_SIZE - 2, progressWidth, 2, BLUE);
    }
    if (entity.itemSlots[1].itemType != ITEM_NONE) {
        // Draw a blue dot to indicate that the output slot is occupied
        gfx_fillRect(entity.x * GRID_SIZE + GRID_SIZE - 4, mapScreenY(entity.y) + GRID_SIZE - 4, 2, 2, BLUE);
    }
}

const EntityBehavior entityCrusherBehavior = {
    .init = entityCrusherInit,
    .update = entityCrusherUpdate,
    .draw = entityDrawSprite,
    .action = entityCrusherAction,
    .onDestroy = nullptr,
    .accept = entityCrusherAccept,
    .drawOverlay = entityCrusherDebugOverlay,
};
