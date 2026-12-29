#pragma once
#include <stdint.h>
#include "../config.h"
#include "../game/Items.h"
#include "../map/Map.h"

// One for every cell a machine can stand on, and the ramps: the player never runs out.
#define MAX_ENTITIES (MAP_TILES_WIDTH * (MAP_MAX_HEIGHT - LOADING_BAY_ROWS) + LOADING_BAY_DOCK_COUNT)

#define ENTITY_NONE 0
#define ENTITY_CONVEYOR 1
#define ENTITY_DRILL 2
#define ENTITY_SMELTER 3    // ore -> bars
#define ENTITY_RAMP 4       // delivers items into the loading bay
#define ENTITY_CRUSHER 5    // crushes ore that must be crushed before smelting (silver)
#define ENTITY_SPLITTER 6   // one belt in at the back, out in turn to the left and the right
#define ENTITY_TYPE_COUNT 7 // keep = last ENTITY_* + 1

#define DEMOLISH_ENTITY 0xFF // Special value for removing an entity

#define MAX_ITEM_SLOTS 2 // Max number of item slots per entity

struct ItemSlot {
    uint8_t itemType = ITEM_NONE; // 0 = empty
    uint8_t progress = 0;         // 0-255, for processing items (e.g., crushing)
    uint8_t inDir = 0;            // direction it was moving when it came in (0 up .. 3 left); belts draw its path from it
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

// Bit for input / output on side `dir` (0 up, 1 right, 2 down, 3 left).
#define IO_IN(dir) ((uint8_t)(ItemDirection::INPUT_UP << (dir)))
#define IO_OUT(dir) ((uint8_t)(ItemDirection::OUTPUT_UP << (dir)))

// Step to the neighbour on side `dir`.
static const int8_t DIR_DX[4] = {0, 1, 0, -1};
static const int8_t DIR_DY[4] = {-1, 0, 1, 0};

// Sprites that are mirror images of others are not kept in flash: the other one is drawn mirrored.
#define FLIP_NONE 0
#define FLIP_H 1 // left <-> right: a machine facing left, from the one facing right
#define FLIP_V 2 // top <-> bottom: facing down, from the one facing up

// The defaults are all 0, so `entities` costs no flash (one that is not would put the whole array in there).
struct Entity {
    uint8_t type = ENTITY_NONE;
    uint8_t x = 0, y = 0;
    uint8_t direction = 0;            // 0: up, 1: right, 2: down, 3: left
    const uint8_t *sprite = nullptr;  // Pointer to the sprite data for this entity: frame 0 of an animated one (SPR_X[0])
    uint8_t idleFrames = 0;           // the first frames of `sprite`, looped while not working; 0 = holds the first working frame
    uint8_t workingFrames = 0;        // the frames after them, looped while working; 0 = looks the same as idle
    uint8_t animTicks = 0;            // game frames per working frame, 0 = holds the first one; the idle ones run at beltAnimTicks
    bool working = false;             // which of the two loops is drawn

    ItemSlot itemSlots[MAX_ITEM_SLOTS];
    uint8_t ioDirection = ItemDirection::NONE; // Direction from which items are accepted
    uint8_t flip = FLIP_NONE;                  // FLIP_*: how `sprite` is mirrored when drawn
};

static_assert(sizeof(void *) != 4 || sizeof(Entity) == 20, "there are MAX_ENTITIES of these in RAM");

struct EntityBehavior {
    void (*init)(Entity &e);
    void (*update)(Entity &e);
    void (*draw)(Entity &e);
    void (*action)(Entity &e);    // nullptr = no action
    void (*onDestroy)(Entity &e); // nullptr = no action
    // Takes `itemType` coming in from side `fromSide` into its own slots; false = no room.
    // entityPush has already checked the IO masks. nullptr = accepts nothing.
    bool (*accept)(Entity &e, uint8_t itemType, uint8_t fromSide);
    void (*drawOverlay)(Entity &e); // drawn after every entity, e.g. items on belts
};

// Bytes of one 16x16 frame of a sprite (4 bpp).
#define SPRITE_FRAME_BYTES (GRID_SIZE * GRID_SIZE / 2)
// Shared draw: blits entity.sprite at the entity's cell, its frame picked from the idle or the working ones
// by the game's frame count, so every entity at the same pace is in step (belts line up). Use as EntityBehavior::draw.
void entityDrawSprite(Entity &entity);
// Alt mode (altMode, Settings.h) only, for a drawOverlay: a progress bar along the bottom of the cell,
// `done` of `total`; and a red dot in its top right corner for an output that is stuck.
void entityDrawProgress(const Entity &entity, uint16_t done, uint16_t total);
void entityDrawBlocked(const Entity &entity);

extern Entity entities[MAX_ENTITIES];

#define ENTITY_MAP_NONE 0xFF // No entity at this position
static_assert(MAX_ENTITIES < ENTITY_MAP_NONE, "an entity's index is one byte");
extern uint8_t entitiesMap[MAP_TILES_WIDTH][MAP_MAX_HEIGHT];

// Whether the machines run: if not, they stand still when drawn, too. updateEntities does not look at it.
extern bool machinesOn;

void initEntities();
// Empties every machine and sets it back to how it was when it was built. The same machines on the same cells run
// the same from here, whatever order they were built in. Moves them within `entities`: keep no pointers to them.
void resetEntities();
// Whether an entity of `entityType` may be built on a map tile of `tileType` (MAP_*).
bool canPlaceEntity(uint8_t tileType, uint8_t entityType);
const char *entityName(uint8_t entityType);
// Places the entity at (x, y), replacing what is there; false (and nothing done) if canPlaceEntity says no.
// It faces `direction` (0 up .. 3 left), or by default the way the last placed entity faced.
#define DIRECTION_FROM_LAST 0xFF
bool placeEntity(int x, int y, uint8_t entityType, uint8_t direction = DIRECTION_FROM_LAST);
void removeEntity(int x, int y);
// Turns the entity to face `direction` (0 up .. 3 left); its items stay. The ramps keep facing up.
void setEntityDirection(Entity &entity, uint8_t direction);
void actionEntity(uint8_t entityIndex);
// Whether actionEntity turns it: every machine but the ramps.
inline bool entityCanRotate(const Entity &entity) {
    return entity.type != ENTITY_RAMP;
}
Entity *getEntityAt(int x, int y);
void updateEntities();
void drawEntities();

// Hands `itemType` to the neighbour on side `dir`, if `from` outputs there, the neighbour
// takes input from that side and has room. The only way items move between entities.
bool entityPush(Entity &from, uint8_t dir, uint8_t itemType);
// Whether entityPush would take the item now, with nothing moved.
bool entityCanPush(const Entity &from, uint8_t dir, uint8_t itemType);
