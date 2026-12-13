#pragma once
#include <stdint.h>
#include "config.h"

#define MAX_ENTITIES 64

#define ENTITY_NONE 0
#define ENTITY_CONVEYOR 1
#define ENTITY_DRILL 2
#define ENTITY_CRUSHER 3

struct Entity {
    uint8_t type = ENTITY_NONE;
    uint8_t x = 0, y = 0;
    uint8_t direction = 0;           // 0: up, 1: right, 2: down, 3: left
    const uint8_t *sprite = nullptr; // Pointer to the sprite data for this entity
};

extern Entity entities[MAX_ENTITIES];
extern uint8_t entitiesMap[GRID_SIZE][MAP_MAX_HEIGHT];

void initEntities();
void placeEntity(int x, int y, uint8_t entityType);
void removeEntity(int x, int y);
void rotateEntity(uint8_t entityIndex);
Entity *getEntityAt(int x, int y);
void drawEntities();
