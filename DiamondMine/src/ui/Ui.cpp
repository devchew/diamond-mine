#include "Ui.h"
#include "../entities/Entity.h"
#include "../map/Map.h"
#include "../sprites/ui.h"
#include "../sprites/icons.h"
#include <string>

uint8_t cursorX = 0;
uint8_t cursorY = 0;
uint8_t selectedHotbarPosition = 0;
#define HOTBAR_SLOTS 5
#define HOTBAR_POSITION_DEMOLISH 6

// inventory
//  item, ammount
struct InventorySlot {
    uint8_t entityType = ENTITY_NONE; // 0 = empty
    uint8_t quantity = 0;             // 0 = empty
};

// inventory array
InventorySlot inventory[6] = {
    {ENTITY_CONVEYOR, 9},
    {ENTITY_DRILL, 2},
    {ENTITY_CRUSHER, 0},
    {ENTITY_NONE, 0},
    {ENTITY_NONE, 0},
    {ENTITY_NONE, 0}};

// entity to icon mapping
static const uint8_t *entityIcons[ENTITY_TYPE_COUNT] = {
    nullptr,
    SPR_CONVEYOR,
    SPR_DRILL,
    SPR_CRUSHER,
    nullptr}; // ENTITY_RAMP: never in the inventory

static void highlightCell(int x, int cellY) {
    // dashed rectangle around the map cell at (x, cellY)
    int y0 = mapScreenY(cellY);
    for (int i = 0; i < GRID_SIZE; i++) {
        if (i % 4 < 2) {
            gfx_pixel(x * GRID_SIZE + i, y0, WHITE);                 // top
            gfx_pixel(x * GRID_SIZE + i, y0 + GRID_SIZE - 1, WHITE); // bottom
            gfx_pixel(x * GRID_SIZE, y0 + i, WHITE);                 // left
            gfx_pixel(x * GRID_SIZE + GRID_SIZE - 1, y0 + i, WHITE); // right
        }
    }
}

static void drawSlot(int x, int y, const uint8_t *icon, const char *text, const bool selected) {
    gfx_roundRect(x, y, 16, 16, 1, selected ? 8 /* #cc6633 */ : 2 /* #222233 */);
    if (icon != nullptr) {
        gfx_blit(icon, x + 2, y + 2, 8, 8, SPRITE_TRANSPARENT);
    }
    if (text != nullptr) {
        gfx_text(x + 15 - gfx_textWidth(text), y + 14, text, WHITE);
    }
}

static void drawHotbar() {
    gfx_fillRect(0, 98, 128, 18, 4 /* #777788 */); // background

    for (int i = 0; i <= HOTBAR_SLOTS; i++) {
        drawSlot(
            1 + i * 18,
            99,
            entityIcons[inventory[i].entityType],
            inventory[i].entityType == ENTITY_NONE ? nullptr : std::to_string(inventory[i].quantity).c_str(),
            selectedHotbarPosition == i);
    }

    drawSlot(111, 99, SPR_DEMOLISH, "REM", selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH);

    // drawSlot(1, 99, SPR_CONVEYOR, "9", selectedHotbar == ENTITY_CONVEYOR);
    // drawSlot(19, 99, SPR_DRILL, "2", selectedHotbar == ENTITY_DRILL);
    // drawSlot(37, 99, SPR_CRUSHER, "5", selectedHotbar == ENTITY_CRUSHER);

    // gfx_fillRect(0, 116, 128, 12, 3 /* #444455 */); // bar
    // gfx_blit(SPR_BUTTON_A, 1, 117, SPR_BUTTON_A_W, SPR_BUTTON_A_H, SPRITE_TRANSPARENT);
    // gfx_blit(SPR_BUTTON_B, 46, 117, SPR_BUTTON_B_W, SPR_BUTTON_B_H, SPRITE_TRANSPARENT);
    // gfx_text(20, 124, "Rotate", WHITE);
    // gfx_text(63, 124, "Select", WHITE);
    // gfx_blit(SPR_BUTTON_SELECT, 89, 117, SPR_BUTTON_SELECT_W, SPR_BUTTON_SELECT_H, SPRITE_TRANSPARENT);
    // gfx_text(107, 124, "Shop", WHITE);
    // gfx_roundRect(1, 99, 16, 16, 1, 2 /* #222233 */);                                    // slot1
    // gfx_roundRect(19, 99, 16, 16, 1, 8 /* #cc6633 */);                                   // slot 2 selected
    // gfx_blit(SPR_CONVEYOR, 3, 101, SPR_CONVEYOR_W, SPR_CONVEYOR_H, SPRITE_TRANSPARENT);  // slot 1 icon
    // gfx_blit(SPR_DRILL, 21, 101, SPR_DRILL_W, SPR_DRILL_H, SPRITE_TRANSPARENT);          // slot 2 icon
    // gfx_text(12, 113, "9", WHITE);                                                       // slot 1 ammount
    // gfx_text(30, 113, "2", WHITE);                                                       // slot 2 ammount
    // gfx_roundRect(111, 99, 16, 16, 1, 2 /* #222233 */);                                  // slot remove
    // gfx_blit(SPR_DEMOLISH, 113, 99, SPR_DEMOLISH_W, SPR_DEMOLISH_H, SPRITE_TRANSPARENT); // slot remove icon
    // gfx_text(114, 113, "REM", WHITE);                                                    // slot remove label
}

static void updateCursor() {
    // Update cursor position based on button input
    if (chgame.justPressed(UP_BUTTON)) {
        // Move cursor up
        cursorY = (cursorY > 0) ? cursorY - 1 : currentMapHeight - 1;
    }
    if (chgame.justPressed(DOWN_BUTTON)) {
        // Move cursor down
        cursorY = (cursorY < currentMapHeight - 1) ? cursorY + 1 : 0;
    }
    if (chgame.justPressed(LEFT_BUTTON)) {
        // Move cursor left
        cursorX = (cursorX > 0) ? cursorX - 1 : MAP_TILES_WIDTH - 1;
    }
    if (chgame.justPressed(RIGHT_BUTTON)) {
        // Move cursor right
        cursorX = (cursorX < MAP_TILES_WIDTH - 1) ? cursorX + 1 : 0;
    }
    // The view follows the cursor (also when it wraps from the bottom to the top).
    scrollToRow(cursorY);
}

static void nextEntity() {
    selectedHotbarPosition++;
    if (selectedHotbarPosition > HOTBAR_POSITION_DEMOLISH) {
        selectedHotbarPosition = 0;
        return;
    }
    if (inventory[selectedHotbarPosition].entityType == ENTITY_NONE) {
        selectedHotbarPosition = HOTBAR_POSITION_DEMOLISH;
        return;
    }
}

static void updateSelectedEntity() {
    if (chgame.justPressed(A_BUTTON)) {
        if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
            uint8_t tile = getTileAt(cursorX, cursorY);
            if (tile != MAP_BAY && tile != MAP_BAY_DOCK) { // the bay's ramps stay
                removeEntity(cursorX, cursorY);
            }
            return;
        }

        if (getEntityAt(cursorX, cursorY) && getEntityAt(cursorX, cursorY)->type == inventory[selectedHotbarPosition].entityType) {
            return;
        }
        placeEntity(cursorX, cursorY, inventory[selectedHotbarPosition].entityType);
        return;
    }

    if (chgame.justPressed(B_BUTTON)) {
        if (getEntityAt(cursorX, cursorY)) {
            actionEntity(entitiesMap[cursorX][cursorY]);
            return;
        }
    }
    if (chgame.justPressed(SELECT_BUTTON)) {
        nextEntity();
    }
}

static const char *entityName(uint8_t entityType) {
    switch (entityType) {
    case ENTITY_NONE:
        return "No Entity";
    case ENTITY_CONVEYOR:
        return "Conveyor";
    case ENTITY_DRILL:
        return "Drill";
    case ENTITY_CRUSHER:
        return "Crusher";
    case ENTITY_RAMP:
        return "Ramp";
    default:
        return "Unknown";
    }
}

inline void drawBar() {
    gfx_fillRect(0, 116, 128, 12, 3 /* #444455 */); // background

    gfx_blit(SPR_BUTTON_A, 1, 117, SPR_BUTTON_A_W, SPR_BUTTON_A_H, SPRITE_TRANSPARENT);
    if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
        gfx_text(20, 124, "Remove", WHITE);
    } else {
        gfx_text(20, 124, "Place", WHITE);
    }

    if (getEntityAt(cursorX, cursorY) && getEntityAt(cursorX, cursorY)->actionName) {
        gfx_blit(SPR_BUTTON_B, 46, 117, SPR_BUTTON_B_W, SPR_BUTTON_B_H, SPRITE_TRANSPARENT);
        gfx_text(63, 124, getEntityAt(cursorX, cursorY)->actionName, WHITE);
    }

    gfx_blit(SPR_BUTTON_SELECT, 89, 117, SPR_BUTTON_SELECT_W, SPR_BUTTON_SELECT_H, SPRITE_TRANSPARENT);
    gfx_text(107, 124, "Shop", WHITE);
}

void initUi() {
    selectedHotbarPosition = 0; // Start with conveyor selected
}

void updateUi() {
    updateCursor();
    updateSelectedEntity();
}

void drawUi() {
    highlightCell(cursorX, cursorY);
    drawBar();
    drawHotbar();
}
