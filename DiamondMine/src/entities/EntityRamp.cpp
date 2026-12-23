#include "EntityRamp.h"
#include "../game/Game.h"
#include "../sprites/loading_bay.h"

// A ramp stands on a dock of the loading bay (MAP_BAY_DOCK, see canPlaceEntity) and takes items
// from below, e.g. from a belt pointing up. Whatever it takes goes straight into the bay,
// with no limit, so a ramp never blocks, and is sold there (gameDeliver).

uint16_t loadingBayItems[ITEM_TYPE_COUNT];

static void entityRampInit(Entity &entity) {
    entity.direction = 0; // always faces up, into the bay; the next belt placed points up too
    entity.sprite = SPR_RAMP;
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
    return true;
}

const EntityBehavior entityRampBehavior = {
    .init = entityRampInit,
    .update = nullptr,
    .draw = entityDrawSprite,
    .action = nullptr,
    .onDestroy = nullptr,
    .accept = entityRampAccept,
    .drawOverlay = nullptr,
};
