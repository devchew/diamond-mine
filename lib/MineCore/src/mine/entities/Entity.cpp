#include "Entity.h"
#include "EntityConveyor.h"
#include "EntityDrill.h"
#include "EntityRamp.h"
#include "EntityProcessor.h"
#include "EntitySplitter.h"
#include "../Hooks.h"
#include "../map/Map.h"

// Behaviour per entity type, indexed by ENTITY_*. nullptr = no behaviour yet.
static const EntityBehavior *const BEHAVIORS[ENTITY_TYPE_COUNT] = {
    nullptr,                 // ENTITY_NONE
    &entityConveyorBehavior, // ENTITY_CONVEYOR
    &entityDrillBehavior,    // ENTITY_DRILL
    &entitySmelterBehavior,  // ENTITY_SMELTER
    &entityRampBehavior,     // ENTITY_RAMP
    &entityCrusherBehavior,  // ENTITY_CRUSHER
    &entitySplitterBehavior, // ENTITY_SPLITTER
};

// Mirrors a frame (GRID_SIZE x GRID_SIZE, 4 bpp, the left pixel in the low nibble) into `out`.
static void flipFrame(const uint8_t *in, uint8_t *out, uint8_t flip) {
    const uint8_t rowBytes = GRID_SIZE / 2;
    for (uint8_t i = 0; i < SPRITE_FRAME_BYTES; i++) {
        if (flip == FLIP_V) {
            out[i] = in[i ^ (SPRITE_FRAME_BYTES - rowBytes)]; // the rows the other way round
        } else {
            uint8_t b = in[i ^ (rowBytes - 1)]; // each row's bytes the other way round, and the pixels in them
            out[i] = b << 4 | b >> 4;
        }
    }
}
static_assert(GRID_SIZE == 16, "flipFrame turns rows and bytes round with XOR: powers of two");

void entityDrawSprite(Entity &entity) {
    // The sprite holds the idle frames, then the working ones.
    const bool working = entity.working && entity.workingFrames;
    const uint8_t count = working ? entity.workingFrames : entity.idleFrames;
    uint8_t frame = working ? entity.idleFrames : 0;
    const uint8_t ticks = working ? entity.animTicks : beltAnimTicks;
    if (ticks && count > 1) {
        frame += (chgame.frameCount / ticks) % count;
    }
    const uint8_t *sprite = entity.sprite + frame * SPRITE_FRAME_BYTES;
    uint8_t flipped[SPRITE_FRAME_BYTES];
    if (entity.flip) {
        flipFrame(sprite, flipped, entity.flip);
        sprite = flipped;
    }
    gfx_blit(sprite, entity.x * GRID_SIZE, mapScreenY(entity.y), GRID_SIZE, GRID_SIZE, SPRITE_TRANSPARENT);
}

#define PROGRESS_COLOUR C_GREEN

void entityDrawProgress(const Entity &entity, uint16_t done, uint16_t total) {
    if (altMode && done) {
        gfx_fillRect(entity.x * GRID_SIZE, mapScreenY(entity.y) + GRID_SIZE - 2, done * GRID_SIZE / total, 1, PROGRESS_COLOUR);
    }
}

void entityDrawBlocked(const Entity &entity) {
    if (altMode) {
        int x = entity.x * GRID_SIZE + GRID_SIZE - 3, y = mapScreenY(entity.y) + 1;
        gfx_fillRect(x, y, 3, 3, C_BLACK);
        gfx_fillRect(x + 1, y + 1, 1, 1, C_RED);
    }
}

bool machinesOn = false;
Entity entities[MAX_ENTITIES];
uint8_t entitiesMap[MAP_TILES_WIDTH][MAP_MAX_HEIGHT];

uint8_t lastPlacedEntityIndex = ENTITY_MAP_NONE; // Keep track of the last placed entity index

void initEntities() {
    for (int i = 0; i < MAX_ENTITIES; i++) {
        entities[i] = Entity{}; // also on a new game: no machine of the last one stays
    }
    for (int i = 0; i < MAP_TILES_WIDTH; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            entitiesMap[i][j] = ENTITY_MAP_NONE; // No entity
        }
    }
    // Every dock of the loading bay gets its ramp; the player never places them.
    for (int i = 0; i < MAP_TILES_WIDTH; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            if (getTileAt(i, j) == MAP_BAY_DOCK) {
                placeEntity(i, j, ENTITY_RAMP);
            }
        }
    }
    lastPlacedEntityIndex = ENTITY_MAP_NONE; // the player's first entity does not face like a ramp
}

// Puts the machines in the order of their cells. They are updated in the order of `entities`, which decides who
// goes first where two belts meet: without this it would depend on the order they were built in.
static void sortEntities() {
    // Row by row; the free places last.
    auto place = [](const Entity &e) { return e.type == ENTITY_NONE ? UINT16_MAX : e.y * MAP_TILES_WIDTH + e.x; };
    const uint16_t last = lastPlacedEntityIndex != ENTITY_MAP_NONE ? place(entities[lastPlacedEntityIndex]) : UINT16_MAX;
    for (int i = 1; i < MAX_ENTITIES; i++) {
        const Entity e = entities[i];
        int j = i;
        for (; j > 0 && place(entities[j - 1]) > place(e); j--) {
            entities[j] = entities[j - 1];
        }
        entities[j] = e;
    }
    lastPlacedEntityIndex = ENTITY_MAP_NONE;
    for (int i = 0; i < MAX_ENTITIES && entities[i].type != ENTITY_NONE; i++) {
        entitiesMap[entities[i].x][entities[i].y] = i;
        if (place(entities[i]) == last) {
            lastPlacedEntityIndex = i;
        }
    }
}

void resetEntities() {
    sortEntities();
    updateBeltAnimTicks(); // init copies it
    for (Entity &e : entities) {
        if (e.type == ENTITY_NONE) {
            continue;
        }
        for (ItemSlot &s : e.itemSlots) {
            s = ItemSlot{};
        }
        e.working = false;
        e.animTicks = 0; // also a splitter's turn
        BEHAVIORS[e.type]->init(e);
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

bool canPlaceEntity(uint8_t tileType, uint8_t entityType) {
    if (entityType == ENTITY_NONE || entityType >= ENTITY_TYPE_COUNT) {
        return false;
    }
    if (entityType == ENTITY_RAMP) {
        return tileType == MAP_BAY_DOCK; // ramps go only on the bay's docks (placed by initEntities)
    }
    if (tileType == MAP_BAY || tileType == MAP_BAY_DOCK || tileType == MAP_STONE) {
        return false; // nothing else on the loading bay; nothing on rock
    }
    if (entityType == ENTITY_DRILL) {
        return mapTileOre(tileType) != ITEM_NONE; // a drill needs ore under it
    }
    return true;
}

const char *entityName(uint8_t entityType) {
    switch (entityType) {
    case ENTITY_CONVEYOR:
        return "Conveyor";
    case ENTITY_DRILL:
        return "Drill";
    case ENTITY_SMELTER:
        return "Smelter";
    case ENTITY_RAMP:
        return "Ramp";
    case ENTITY_CRUSHER:
        return "Crusher";
    case ENTITY_SPLITTER:
        return "Splitter";
    default:
        return "Nothing";
    }
}

bool placeEntity(int x, int y, uint8_t entityType, uint8_t direction) {
    if (x >= 0 && x < MAP_TILES_WIDTH && y >= 0 && y < MAP_MAX_HEIGHT && canPlaceEntity(getTileAt(x, y), entityType)) {
        removeEntity(x, y); // Remove any existing entity at this position
        uint8_t firstFreeEntityIndex = getFirstFreeEntityIndex();
        if (firstFreeEntityIndex == MAX_ENTITIES) {
            // No free entity slot available
            return false;
        }
        if (direction == DIRECTION_FROM_LAST) { // the way the last placed entity faces, or right
            direction = lastPlacedEntityIndex != ENTITY_MAP_NONE ? entities[lastPlacedEntityIndex].direction : 1;
        }
        entities[firstFreeEntityIndex] = Entity{}; // drop items and IO left by the slot's previous entity
        entities[firstFreeEntityIndex].type = entityType;
        entities[firstFreeEntityIndex].x = x;
        entities[firstFreeEntityIndex].y = y;
        entities[firstFreeEntityIndex].direction = direction;

        const EntityBehavior *b = BEHAVIORS[entityType];

        if (b && b->init) {
            b->init(entities[firstFreeEntityIndex]);
        }

        entitiesMap[x][y] = firstFreeEntityIndex;
        lastPlacedEntityIndex = firstFreeEntityIndex;
        return true;
    }
    return false;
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

void setEntityDirection(Entity &entity, uint8_t direction) {
    if (entity.type == ENTITY_NONE || entity.type == ENTITY_RAMP) {
        return;
    }
    entity.direction = direction & 3;
    const EntityBehavior *b = BEHAVIORS[entity.type];
    if (b && b->init) {
        b->init(entity); // sprite and IO follow the direction; init leaves the item slots alone
    }
}

void actionEntity(uint8_t entityIndex) {
    const EntityBehavior *b = BEHAVIORS[entities[entityIndex].type];

    if (b && b->action) {
        b->action(entities[entityIndex]);
    }
}

Entity *getEntityAt(int x, int y) {
    if (x >= 0 && x < MAP_TILES_WIDTH && y >= 0 && y < MAP_MAX_HEIGHT) {
        uint8_t entityIndex = entitiesMap[x][y];
        if (entityIndex != ENTITY_MAP_NONE) {
            return &entities[entityIndex];
        }
    }
    return nullptr;
}

bool entityPush(Entity &from, uint8_t dir, uint8_t itemType) {
    dir &= 3;
    if (itemType == ITEM_NONE || !(from.ioDirection & IO_OUT(dir))) {
        return false;
    }
    Entity *to = getEntityAt(from.x + DIR_DX[dir], from.y + DIR_DY[dir]);
    uint8_t fromSide = (dir + 2) % 4; // the side of `to` facing `from`
    if (!to || !(to->ioDirection & IO_IN(fromSide))) {
        return false;
    }
    const EntityBehavior *b = BEHAVIORS[to->type];
    return b && b->accept && b->accept(*to, itemType, fromSide);
}

bool entityCanPush(const Entity &from, uint8_t dir, uint8_t itemType) {
    dir &= 3;
    if (itemType == ITEM_NONE || !(from.ioDirection & IO_OUT(dir))) {
        return false;
    }
    const Entity *to = getEntityAt(from.x + DIR_DX[dir], from.y + DIR_DY[dir]);
    uint8_t fromSide = (dir + 2) % 4;
    if (!to || !(to->ioDirection & IO_IN(fromSide))) {
        return false;
    }
    if (to->type == ENTITY_RAMP) {
        return true; // a ramp takes everything (and its accept delivers it: not to be tried)
    }
    const EntityBehavior *b = BEHAVIORS[to->type];
    Entity copy = *to; // the others only fill their own slots: try it on a copy
    return b && b->accept && b->accept(copy, itemType, fromSide);
}

void updateEntities() {
    for (int i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type != ENTITY_NONE) {
            const EntityBehavior *b = BEHAVIORS[entities[i].type];
            if (b && b->update) {
                b->update(entities[i]);
            }
        }
    }
}

// An entity is drawn if its row, or a row next to it, is on screen: items on a belt
// can stick out up to half a cell into the neighbouring row.
static bool isEntityOnScreen(const Entity &entity) {
    return isRowVisible(entity.y) || isRowVisible(entity.y - 1) || isRowVisible(entity.y + 1);
}

void drawEntities() {
    updateBeltAnimTicks();
    // Keep everything inside the map area, so nothing spills over the bottom bar.
    gfx_setClip(0, 0, MAP_TILES_WIDTH * GRID_SIZE, MAP_TILES_HEIGHT_MAX_VISIBLE * GRID_SIZE);
    for (int i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type != ENTITY_NONE && isEntityOnScreen(entities[i])) {
            const EntityBehavior *b = BEHAVIORS[entities[i].type];
            if (b && b->draw) {
                b->draw(entities[i]);
            }
        }
    }
    // Second pass, so an item crossing into the next cell is not painted over by its belt.
    for (int i = 0; i < MAX_ENTITIES; i++) {
        if (entities[i].type != ENTITY_NONE && isEntityOnScreen(entities[i])) {
            const EntityBehavior *b = BEHAVIORS[entities[i].type];
            if (b && b->drawOverlay) {
                b->drawOverlay(entities[i]);
            }
        }
    }
    gfx_resetClip();
}
