#include "EntitySplitter.h"
#include "../game/Game.h"
#include "../map/Map.h"
#include "../sprites/splitter.h"

// itemSlots[0]: the item going through; its progress runs from the back edge (0) to the centre
// (SPLITTER_CENTRE), at the belts' speed, where it waits for a side to take it.
// itemSlots[1].progress: the side to try first next time, 0 left, 1 right.
#define SPLITTER_CENTRE 128

// By direction, frame 0 here.
static const uint8_t *const SPLITTER_SPRITES[4] = {SPR_SPLITTER_U[0], SPR_SPLITTER_R[0], SPR_SPLITTER_D[0], SPR_SPLITTER_L[0]};
#define SPLITTER_FRAMES SPR_SPLITTER_D_FRAMES
static_assert(SPR_SPLITTER_U_FRAMES == SPLITTER_FRAMES && SPR_SPLITTER_R_FRAMES == SPLITTER_FRAMES && SPR_SPLITTER_L_FRAMES == SPLITTER_FRAMES,
              "every splitter sprite has the same number of frames");

static void entitySplitterInit(Entity &entity) {
    uint8_t d = entity.direction & 3;
    entity.sprite = SPLITTER_SPRITES[d];
    entity.idleFrames = SPLITTER_FRAMES; // its belts always run; idle frames go at the belts' pace (beltAnimTicks)
    entity.workingFrames = 0;
    entity.actionName = "Rotate";
    entity.ioDirection = IO_IN((d + 2) & 3) | IO_OUT((d + 3) & 3) | IO_OUT((d + 1) & 3); // in at the back, out at the left and right
}

static void entitySplitterUpdate(Entity &entity) {
    ItemSlot &s = entity.itemSlots[0];
    if (s.itemType == ITEM_NONE) {
        return;
    }
    if (s.progress < SPLITTER_CENTRE) {
        uint8_t next = s.progress + beltSpeed();
        if (next < SPLITTER_CENTRE) {
            s.progress = next;
            return;
        }
        s.progress = SPLITTER_CENTRE; // at the centre: out at once if a side has room
    }
    uint8_t &turn = entity.itemSlots[1].progress;
    for (uint8_t i = 0; i < 2; i++) {
        uint8_t side = (turn + i) & 1;
        if (entityPush(entity, (entity.direction + (side ? 1 : 3)) & 3, s.itemType)) {
            s = ItemSlot{};
            turn = side ^ 1;
            return;
        }
    }
}

static bool entitySplitterAccept(Entity &entity, uint8_t itemType, uint8_t fromSide) {
    ItemSlot &s = entity.itemSlots[0];
    if (s.itemType != ITEM_NONE) {
        return false;
    }
    s.itemType = itemType;
    s.quantity = 1;
    s.progress = 0;
    return true;
}

// The item, from the back edge to the centre.
static void entitySplitterDrawItem(Entity &entity) {
    const ItemSlot &s = entity.itemSlots[0];
    if (s.itemType == ITEM_NONE) {
        return;
    }
    uint8_t d = entity.direction & 3;
    const int half = GRID_SIZE / 2;
    int back = half - s.progress * half / SPLITTER_CENTRE; // px behind the centre
    int px = entity.x * GRID_SIZE + half - DIR_DX[d] * back;
    int py = mapScreenY(entity.y) + half - DIR_DY[d] * back;
    gfx_blit(SPR_ITEMS[s.itemType], px - ITEM_W / 2, py - ITEM_H / 2, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
    if (s.progress >= SPLITTER_CENTRE) {
        entityDrawBlocked(entity); // no side has room
    }
}

static void entitySplitterRotate(Entity &entity) {
    entity.direction = (entity.direction + 1) & 3;
    entitySplitterInit(entity);
}

const EntityBehavior entitySplitterBehavior = {
    .init = entitySplitterInit,
    .update = entitySplitterUpdate,
    .draw = entityDrawSprite,
    .action = entitySplitterRotate,
    .onDestroy = nullptr,
    .accept = entitySplitterAccept,
    .drawOverlay = entitySplitterDrawItem,
};
