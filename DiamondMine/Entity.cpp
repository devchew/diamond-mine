#include "Entity.h"

Entity entities[MAX_ENTITIES];
uint8_t entitiesMap[GRID_SIZE][MAP_MAX_HEIGHT];

void initEntities() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            entitiesMap[i][j] = ENTITY_NONE; // No entity
        }
    }
}

uint8_t getFirstFreeEntityIndex() {
    for (uint8_t i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type == ENTITY_NONE) {
            return i;
        }
    }
    return MAX_ENTITIES; // No free entity
}

void placeEntity(int x, int y, uint8_t entityType) {
    if (entityType == ENTITY_NONE) {
        return; // Do not place an empty entity
    }
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        uint8_t firstFreeEntityIndex = getFirstFreeEntityIndex();
        if (firstFreeEntityIndex == MAX_ENTITIES) {
            // No free entity slot available
            return;
        }
        entities[firstFreeEntityIndex].type = entityType;
        entities[firstFreeEntityIndex].x = x;
        entities[firstFreeEntityIndex].y = y;

        switch (entityType) {
        case ENTITY_CONVEYOR:
            entities[firstFreeEntityIndex].sprite = SPR_CONVEYOR;
            break;
        case ENTITY_DRILL:
            entities[firstFreeEntityIndex].sprite = SPR_DRILL;
            break;
        default:
            entities[firstFreeEntityIndex].sprite = nullptr;
            break;
        }

        entitiesMap[x][y] = firstFreeEntityIndex;
    }
}

void removeEntity(int x, int y) {
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        entitiesMap[x][y] = ENTITY_NONE;
    }
}

Entity *getEntityAt(int x, int y) {
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        uint8_t entityType = entitiesMap[x][y];
        if (entityType != ENTITY_NONE) {
            for (int i = 0; i < MAX_ENTITIES; i++) {
                if (entities[i].type == entityType && entities[i].x == x && entities[i].y == y) {
                    return &entities[i];
                }
            }
        }
    }
    return nullptr;
}

void drawEntities() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            if (entitiesMap[i][j] != ENTITY_NONE) {
                gfx_blit(entities[entitiesMap[i][j]].sprite, i * GRID_SIZE, j * GRID_SIZE, GRID_SIZE, GRID_SIZE, SPRITE_TRANSPARENT);
            }
        }
    }
}
