#pragma once
#include <stdint.h>
#include "../../config.h"

#define MAX_ENTITIES 64

#define ENTITY_NONE 0
#define ENTITY_CONVEYOR 1
#define ENTITY_DRILL 2
#define ENTITY_CRUSHER 3
#define ENTITY_TYPE_COUNT 4 // keep = last ENTITY_* + 1

#define ITEM_NONE 0
#define ITEM_STONE 1

#define MAX_ITEM_SLOTS 2 // Max number of item slots per entity

struct ItemSlot {
    uint8_t itemType = ITEM_NONE; // 0 = empty
    uint8_t quantity = 0;         // 0 = empty
    uint8_t progress = 0;         // 0-255, for processing items (e.g., crushing)
};

// each direction is a bitmask, so we can combine them to represent multiple directions
// first 4 bits are for input directions, next 4 bits are for output directions
namespace ItemDirection {
constexpr uint8_t NONE = 0;         // b00000000
constexpr uint8_t INPUT_UP = 16;    // b00010000
constexpr uint8_t INPUT_RIGHT = 32; // b00100000
constexpr uint8_t INPUT_DOWN = 64;  // b01000000
constexpr uint8_t INPUT_LEFT = 128; // b10000000
constexpr uint8_t OUTPUT_UP = 1;    // b00000001
constexpr uint8_t OUTPUT_RIGHT = 2; // b00000010
constexpr uint8_t OUTPUT_DOWN = 4;  // b00000100
constexpr uint8_t OUTPUT_LEFT = 8;  // b00001000
} // namespace ItemDirection

struct Entity {
    uint8_t type = ENTITY_NONE;
    uint8_t x = 0, y = 0;
    uint8_t direction = 0;            // 0: up, 1: right, 2: down, 3: left
    const uint8_t *sprite = nullptr;  // Pointer to the sprite data for this entity
    const char *actionName = nullptr; // Name of the action, if any

    ItemSlot itemSlots[MAX_ITEM_SLOTS];
    uint8_t ioDirection = ItemDirection::NONE; // Direction from which items are accepted
};

struct EntityBehavior {
    void (*init)(Entity &e);
    void (*update)(Entity &e);
    void (*draw)(Entity &e);
    void (*action)(Entity &e);    // nullptr = no action
    void (*onDestroy)(Entity &e); // nullptr = no action
};

// Shared draw: blits entity.sprite at the entity's cell. Use as EntityBehavior::draw.
void entityDrawSprite(Entity &entity);

extern Entity entities[MAX_ENTITIES];

#define ENTITY_MAP_NONE 0xFF // No entity at this position
extern uint8_t entitiesMap[GRID_SIZE][MAP_MAX_HEIGHT];

void initEntities();
void placeEntity(int x, int y, uint8_t entityType);
void removeEntity(int x, int y);
void actionEntity(uint8_t entityIndex);
Entity *getEntityAt(int x, int y);
void drawEntities();
