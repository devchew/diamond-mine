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

void updateEntitySprite(Entity &entity) {
    switch (entity.type) {
    case ENTITY_CONVEYOR:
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
        break;
    case ENTITY_DRILL:
        entity.sprite = SPR_DRILL;
        break;
    default:
        entity.sprite = nullptr;
        break;
    }
}
uint8_t lastPlacedEntityIndex = 0; // Keep track of the last placed entity index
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
        entities[firstFreeEntityIndex].direction = lastPlacedEntityIndex ? entities[lastPlacedEntityIndex].direction : 1; // Use the direction of the last placed entity or default to 1 (right)

        updateEntitySprite(entities[firstFreeEntityIndex]);

        entitiesMap[x][y] = firstFreeEntityIndex;
        lastPlacedEntityIndex = firstFreeEntityIndex;
    }
}

void removeEntity(int x, int y) {
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        entitiesMap[x][y] = ENTITY_NONE;
    }
}

void rotateEntity(uint8_t entityIndex) {
    if (entityIndex < MAX_ENTITIES) {
        entities[entityIndex].direction = (entities[entityIndex].direction + 1) % 4; // Rotate clockwise
        updateEntitySprite(entities[entityIndex]);
    }
}

Entity *getEntityAt(int x, int y) {
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        uint8_t entityType = entitiesMap[x][y];
        if (entityType != ENTITY_NONE) {
            return &entities[entityType];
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
