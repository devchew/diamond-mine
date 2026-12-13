#include "EntityConveyor.h"

static void entityConveyorUpdate(Entity &entity) {
    // Conveyor logic: move items in the direction of the conveyor
    // For simplicity, we won't implement item movement here.
    // In a full implementation, you would check for items on the conveyor and move them accordingly.
}

static void entityConveyorDraw(Entity &entity) {
    // Draw the conveyor sprite based on its direction
    gfx_blit(entity.sprite, entity.x * GRID_SIZE, entity.y * GRID_SIZE, GRID_SIZE, GRID_SIZE, SPRITE_TRANSPARENT);
}

static void entityConveyorUpdateSprite(Entity &entity) {
    switch (entity.direction) {
    case 0: // Up
        entity.sprite = SPR_CONVEYOR_U;
        break;
    case 1: // Right
        entity.sprite = SPR_CONVEYOR_R;
        break;
    case 2: // Down
        entity.sprite = SPR_CONVEYOR_D;
        break;
    case 3: // Left
        entity.sprite = SPR_CONVEYOR_L;
        break;
    default:
        entity.sprite = SPR_CONVEYOR_R; // Default sprite if direction is invalid
        break;
    }
}

static void entityConveyorRotate(Entity &entity) {
    entity.direction = (entity.direction + 1) % 4; // Rotate clockwise
    entityConveyorUpdateSprite(entity);
}

const EntityBehavior entityConveyorBehavior = {
    .init = entityConveyorUpdateSprite,
    .update = entityConveyorUpdate,
    .draw = entityConveyorDraw,
    .action = entityConveyorRotate, // Assign the rotation function
    .onDestroy = nullptr            // No special cleanup needed
};
