#include "EntitySplitter.h"
#include "../game/Game.h"
#include "../map/Map.h"
#include "../sprites/splitter.h"

// Items ride through it like on a belt, up to two, the first in itemSlots[0]: progress runs from the back
// edge (0) to the centre (SPLITTER_CENTRE), where the item turns left or right, then on to that side's
// edge (SPLITTER_EDGE), at the belts' speed; inDir is the side it turned to (0 up .. 3 left). The second
// keeps SPLITTER_GAP behind the first, so it reaches the centre only once the first has gone.
// It turns to the side whose turn it is, or to the other one if that has no room; with no room on either
// side it waits at the centre. The turn is kept in animTicks (unused: the splitter has no working frames).
#define SPLITTER_CENTRE 128
#define SPLITTER_EDGE 255
#define SPLITTER_GAP 128 // as on a belt
#define splitterTurn(e) ((e).animTicks) // 0: left next, 1: right next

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

// The side `side` (0 left, 1 right) of a splitter facing `direction`.
static uint8_t splitterSide(uint8_t direction, uint8_t side) {
    return (direction + (side ? 1 : 3)) & 3;
}

static uint8_t step(uint8_t progress, uint8_t speed, uint8_t limit) {
    return progress + speed < limit ? progress + speed : limit;
}

static void entitySplitterUpdate(Entity &entity) {
    ItemSlot *s = entity.itemSlots;
    if (s[0].itemType == ITEM_NONE) {
        return; // kept packed: no first item, no items
    }
    const uint8_t speed = beltSpeed();

    // The first item: to the centre, turn, to the edge, out.
    ItemSlot &f = s[0];
    if (f.progress < SPLITTER_CENTRE) {
        f.progress = step(f.progress, speed, SPLITTER_CENTRE); // it turns in the frame it gets there
    }
    if (f.progress == SPLITTER_CENTRE) {
        for (uint8_t i = 0; i < 2; i++) {
            uint8_t side = (splitterTurn(entity) + i) & 1, dir = splitterSide(entity.direction, side);
            if (entityCanPush(entity, dir, f.itemType)) {
                f.inDir = dir;
                f.progress++; // past the centre: on its way out
                splitterTurn(entity) = side ^ 1;
                break;
            }
        }
    }
    if (f.progress > SPLITTER_CENTRE) {
        f.progress = step(f.progress, speed, SPLITTER_EDGE);
        if (f.progress == SPLITTER_EDGE) {
            if (!(entity.ioDirection & IO_OUT(f.inDir))) {
                f.progress = SPLITTER_CENTRE; // the splitter was turned round: that side is no exit now, pick again
            } else if (entityPush(entity, f.inDir, f.itemType)) {
                s[0] = s[1];
                s[1] = ItemSlot{};
                return;
            }
        }
    }

    // The second follows, SPLITTER_GAP behind.
    if (s[1].itemType != ITEM_NONE) {
        uint8_t limit = f.progress >= SPLITTER_GAP ? f.progress - SPLITTER_GAP : 0;
        if (limit > SPLITTER_CENTRE) {
            limit = SPLITTER_CENTRE;
        }
        if (s[1].progress < limit) {
            s[1].progress = step(s[1].progress, speed, limit);
        }
    }
}

// Room at the back edge: a free slot and the item ahead far enough in.
static bool entitySplitterAccept(Entity &entity, uint8_t itemType, uint8_t fromSide) {
    ItemSlot *s = entity.itemSlots;
    uint8_t i = s[0].itemType == ITEM_NONE ? 0 : 1;
    if (s[i].itemType != ITEM_NONE || (i == 1 && s[0].progress < SPLITTER_GAP)) {
        return false;
    }
    s[i].itemType = itemType;
    s[i].quantity = 1;
    s[i].progress = 0;
    return true;
}

// Each item: from the back edge to the centre, then on to the side it turned to.
static void entitySplitterDrawItem(Entity &entity) {
    const int half = GRID_SIZE / 2;
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        const ItemSlot &s = entity.itemSlots[i];
        if (s.itemType == ITEM_NONE) {
            break;
        }
        int px = entity.x * GRID_SIZE + half, py = mapScreenY(entity.y) + half;
        if (s.progress <= SPLITTER_CENTRE) {
            uint8_t d = entity.direction & 3;
            int back = half - s.progress * half / SPLITTER_CENTRE; // px behind the centre
            px -= DIR_DX[d] * back;
            py -= DIR_DY[d] * back;
        } else {
            int on = (s.progress - SPLITTER_CENTRE) * half / (SPLITTER_EDGE - SPLITTER_CENTRE); // px past the centre
            px += DIR_DX[s.inDir] * on;
            py += DIR_DY[s.inDir] * on;
        }
        gfx_blit(SPR_ITEMS[s.itemType], px - ITEM_W / 2, py - ITEM_H / 2, ITEM_W, ITEM_H, SPRITE_TRANSPARENT);
    }
    const ItemSlot &f = entity.itemSlots[0];
    if (f.itemType != ITEM_NONE && (f.progress == SPLITTER_CENTRE || f.progress == SPLITTER_EDGE)) {
        entityDrawBlocked(entity); // neither side has room / its side has none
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
