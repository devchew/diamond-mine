#pragma once
#include <stdint.h>
#include "../../config.h"

#define MAX_ENTITIES 64

#define ENTITY_NONE 0
#define ENTITY_CONVEYOR 1
#define ENTITY_DRILL 2
#define ENTITY_CRUSHER 3
#define ENTITY_TYPE_COUNT 4 // keep = last ENTITY_* + 1

struct Entity {
    uint8_t type = ENTITY_NONE;
    uint8_t x = 0, y = 0;
    uint8_t direction = 0;            // 0: up, 1: right, 2: down, 3: left
    const uint8_t *sprite = nullptr;  // Pointer to the sprite data for this entity
    const char *actionName = nullptr; // Name of the action, if any
    uint8_t inputItem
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
