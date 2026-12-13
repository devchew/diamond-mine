#include "Entity.h"
#include "EntityConveyor.h"
#include "EntityCrusher.h"
#include "EntityDrill.h"

// Behaviour per entity type, indexed by ENTITY_*. nullptr = no behaviour yet.
static const EntityBehavior *const BEHAVIORS[ENTITY_TYPE_COUNT] = {
    nullptr,                 // ENTITY_NONE
    &entityConveyorBehavior, // ENTITY_CONVEYOR
    &entityDrillBehavior,    // ENTITY_DRILL
    &entityCrusherBehavior,  // ENTITY_CRUSHER
};

void entityDrawSprite(Entity &entity) {
    gfx_blit(entity.sprite, entity.x * GRID_SIZE, entity.y * GRID_SIZE, GRID_SIZE, GRID_SIZE, SPRITE_TRANSPARENT);
}

Entity entities[MAX_ENTITIES];
uint8_t entitiesMap[GRID_SIZE][MAP_MAX_HEIGHT];

void initEntities() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            entitiesMap[i][j] = ENTITY_MAP_NONE; // No entity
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

uint8_t lastPlacedEntityIndex = ENTITY_MAP_NONE; // Keep track of the last placed entity index
void placeEntity(int x, int y, uint8_t entityType) {
    if (entityType == ENTITY_NONE) {
        return; // Do not place an empty entity
    }
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        removeEntity(x, y); // Remove any existing entity at this position
        uint8_t firstFreeEntityIndex = getFirstFreeEntityIndex();
        if (firstFreeEntityIndex == MAX_ENTITIES) {
            // No free entity slot available
            return;
        }
        entities[firstFreeEntityIndex].type = entityType;
        entities[firstFreeEntityIndex].x = x;
        entities[firstFreeEntityIndex].y = y;
        entities[firstFreeEntityIndex].direction = lastPlacedEntityIndex != ENTITY_MAP_NONE ? entities[lastPlacedEntityIndex].direction : 1; // Use the direction of the last placed entity or default to 1 (right)

        const EntityBehavior *b = BEHAVIORS[entityType];

        if (b && b->init) {
            b->init(entities[firstFreeEntityIndex]);
        }

        entitiesMap[x][y] = firstFreeEntityIndex;
        lastPlacedEntityIndex = firstFreeEntityIndex;
    }
}

void removeEntity(int x, int y) {
    Entity *e = getEntityAt(x, y);
    if (!e) {
        return;
    }
    const EntityBehavior *b = BEHAVIORS[e->type];
    if (b && b->onDestroy) {
        b->onDestroy(*e);
    }
    e->type = ENTITY_NONE; // frees the slot, drawEntities skips it
    entitiesMap[x][y] = ENTITY_MAP_NONE;
}

void actionEntity(uint8_t entityIndex) {
    const EntityBehavior *b = BEHAVIORS[entities[entityIndex].type];

    if (b && b->action) {
        b->action(entities[entityIndex]);
    }
}

Entity *getEntityAt(int x, int y) {
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        uint8_t entityIndex = entitiesMap[x][y];
        if (entityIndex != ENTITY_MAP_NONE) {
            return &entities[entityIndex];
        }
    }
    return nullptr;
}

void drawEntities() {
    for (int i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type != ENTITY_NONE) {
            const EntityBehavior *b = BEHAVIORS[entities[i].type];
            if (b && b->draw) {
                b->draw(entities[i]);
            }
        }
    }
}
