#include "EntityConveyor.h"
#include "../sprites/conveyor.h"

static void updateIO(Entity &entity) {
    switch (entity.direction) {
    case 0: // Up
        entity.ioDirection = ItemDirection::OUTPUT_UP | ItemDirection::INPUT_DOWN | ItemDirection::INPUT_LEFT | ItemDirection::INPUT_RIGHT;
        break;
    case 1: // Right
        entity.ioDirection = ItemDirection::OUTPUT_RIGHT | ItemDirection::INPUT_LEFT | ItemDirection::INPUT_UP | ItemDirection::INPUT_DOWN;
        break;
    case 2: // Down
        entity.ioDirection = ItemDirection::OUTPUT_DOWN | ItemDirection::INPUT_UP | ItemDirection::INPUT_LEFT | ItemDirection::INPUT_RIGHT;
        break;
    case 3: // Left
        entity.ioDirection = ItemDirection::OUTPUT_LEFT | ItemDirection::INPUT_RIGHT | ItemDirection::INPUT_UP | ItemDirection::INPUT_DOWN;
        break;
    }
}

// Direction: 0 up, 1 right, 2 down, 3 left (see Entity::direction).
static const int8_t DIR_DX[4] = {0, 1, 0, -1};
static const int8_t DIR_DY[4] = {-1, 0, 1, 0};

// Sprite by [direction items come in][direction they go out]:
// equal = straight belt, perpendicular = corner, opposite = unused.
static const uint8_t *const CONVEYOR_SPRITES[4][4] = {
    /* in up    */ {SPR_CONVEYOR_U, SPR_CONVEYOR_UR, nullptr, SPR_CONVEYOR_UL},
    /* in right */ {SPR_CONVEYOR_RU, SPR_CONVEYOR_R, SPR_CONVEYOR_RD, nullptr},
    /* in down  */ {nullptr, SPR_CONVEYOR_DR, SPR_CONVEYOR_D, SPR_CONVEYOR_DL},
    /* in left  */ {SPR_CONVEYOR_LU, nullptr, SPR_CONVEYOR_LD, SPR_CONVEYOR_L},
};

static void entityConveyorUpdate(Entity &entity) {
    // Conveyor logic: move items in the direction of the conveyor
    // For simplicity, we won't implement item movement here.
    // In a full implementation, you would check for items on the conveyor and move them accordingly.
}

// True if the conveyor on side `side` of this one points into it.
static bool feedsFrom(const Entity &entity, uint8_t side) {
    Entity *n = getEntityAt(entity.x + DIR_DX[side], entity.y + DIR_DY[side]);
    return n && n->type == ENTITY_CONVEYOR && n->direction == (side + 2) % 4;
}

// Direction items come in: straight unless the only feeder is on one side.
static uint8_t conveyorInput(const Entity &entity) {
    uint8_t out = entity.direction & 3;
    uint8_t back = (out + 2) % 4, left = (out + 3) % 4, right = (out + 1) % 4;
    if (feedsFrom(entity, back)) {
        return out;
    }
    bool fromLeft = feedsFrom(entity, left), fromRight = feedsFrom(entity, right);
    if (fromLeft != fromRight) {
        return fromLeft ? right : left; // fed from the left, items move right
    }
    return out;
}

// Picks a straight or corner sprite from the neighbours, so it follows any change to them.
static void entityConveyorDraw(Entity &entity) {
    entity.sprite = CONVEYOR_SPRITES[conveyorInput(entity)][entity.direction & 3];
    entityDrawSprite(entity);
}

static void entityConveyorInit(Entity &entity) {
    entity.sprite = CONVEYOR_SPRITES[entity.direction & 3][entity.direction & 3];
    updateIO(entity);
}

static void entityConveyorRotate(Entity &entity) {
    entity.direction = (entity.direction + 1) % 4; // Rotate clockwise
    updateIO(entity);
}

const EntityBehavior entityConveyorBehavior = {
    .init = entityConveyorInit,
    .update = entityConveyorUpdate,
    .draw = entityConveyorDraw,
    .action = entityConveyorRotate, // Assign the rotation function
    .onDestroy = nullptr            // No special cleanup needed
};
