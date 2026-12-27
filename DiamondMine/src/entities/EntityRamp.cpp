#include "EntityRamp.h"
#include "EntityConveyor.h"
#include "../game/Game.h"
#include "../map/Map.h"
#include "../sprites/loading_bay.h"

// A ramp stands on a dock of the loading bay (MAP_BAY_DOCK, see canPlaceEntity) and takes items
// from below, e.g. from a belt pointing up. Whatever it takes is sold at once (gameDeliver), with
// no limit, so a ramp never blocks. The item then rides up the ramp and into the warehouse: its
// itemSlots hold the ones on the way, progress = how far up (0 = the bottom edge).

uint16_t loadingBayItems[ITEM_TYPE_COUNT];

// Progress per frame: beltSpeed(), as a belt: an item leaves the belt and goes on at its pace.
#define RAMP_DOOR_Y 10 // the warehouse door: the item is hidden above this row of the ramp sprite
#define RAMP_GONE 176  // progress at which the item is wholly through the door: its bottom edge above RAMP_DOOR_Y

static void entityRampInit(Entity &entity) {
    entity.direction = 0; // always faces up, into the bay; the next belt placed points up too
    entity.sprite = SPR_RAMP[0];
    entity.idleFrames = 0; // always working
    entity.workingFrames = SPR_RAMP_FRAMES;
    entity.working = true;
    entity.animTicks = beltAnimTicks; // its belt runs with the belts
    entity.actionName = nullptr; // nothing to rotate
    entity.ioDirection = IO_IN(2);
}

static bool entityRampAccept(Entity &entity, uint8_t itemType, uint8_t fromSide) {
    if (itemType >= ITEM_TYPE_COUNT) {
        return false;
    }
    if (loadingBayItems[itemType] < UINT16_MAX) {
        loadingBayItems[itemType]++;
    }
    gameDeliver(itemType);
    // Show it riding in, if a slot is free; if not, it is sold all the same.
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        ItemSlot &s = entity.itemSlots[i];
        if (s.itemType == ITEM_NONE) {
            s.itemType = itemType;
            s.quantity = 1;
            s.progress = 0;
            break;
        }
    }
    return true;
}

static void entityRampUpdate(Entity &entity) {
    const uint8_t speed = beltSpeed();
    entity.animTicks = beltAnimTicks;
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        ItemSlot &s = entity.itemSlots[i];
        if (s.itemType == ITEM_NONE) {
            continue;
        }
        if (s.progress >= RAMP_GONE - speed) {
            s = ItemSlot{}; // through the door
        } else {
            s.progress += speed;
        }
    }
}

// The items riding up, cut off at the door so they seem to go into the warehouse. Their lower half
// starts on the belt below (where the belt drew it last), so the cut-out reaches into that row.
static void entityRampDrawItems(Entity &entity) {
    int x = entity.x * GRID_SIZE, cellY = mapScreenY(entity.y);
    int top = cellY + RAMP_DOOR_Y;
    int bottom = cellY + GRID_SIZE + ITEM_H / 2;
    const int mapBottom = MAP_TILES_HEIGHT_MAX_VISIBLE * GRID_SIZE;
    if (top < 0) {
        top = 0;
    }
    if (bottom > mapBottom) {
        bottom = mapBottom;
    }
    if (bottom <= top) {
        return;
    }
    gfx_setClip(x, top, GRID_SIZE, bottom - top);
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        const ItemSlot &s = entity.itemSlots[i];
        if (s.itemType == ITEM_NONE) {
            continue;
        }
        int cy = cellY + GRID_SIZE - s.progress * GRID_SIZE / 256; // centre: from the bottom edge up
        gfx_blit(SPR_ITEMS[s.itemType], x + (GRID_SIZE - ITEM_W) / 2, cy - ITEM_H / 2, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
    }
    gfx_setClip(0, 0, MAP_TILES_WIDTH * GRID_SIZE, mapBottom); // back to drawEntities' clip
}

const EntityBehavior entityRampBehavior = {
    .init = entityRampInit,
    .update = entityRampUpdate,
    .draw = entityDrawSprite,
    .action = nullptr,
    .onDestroy = nullptr,
    .accept = entityRampAccept,
    .drawOverlay = entityRampDrawItems,
};
