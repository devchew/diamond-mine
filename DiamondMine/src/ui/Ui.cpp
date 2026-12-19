#include "Ui.h"
#include "../entities/Entity.h"
#include "../map/Map.h"
#include "../sprites/ui.h"

uint8_t cursorX = 0;
uint8_t cursorY = 0;
uint8_t selectedEntity = ENTITY_NONE;

static void highlightCell(int x, int y) {
    // dashed rectangle around the cell at (x, y)
    for (int i = 0; i < GRID_SIZE; i++) {
        if (i % 4 < 2) {
            gfx_pixel(x * GRID_SIZE + i, y * GRID_SIZE, WHITE);                 // top
            gfx_pixel(x * GRID_SIZE + i, y * GRID_SIZE + GRID_SIZE - 1, WHITE); // bottom
            gfx_pixel(x * GRID_SIZE, y * GRID_SIZE + i, WHITE);                 // left
            gfx_pixel(x * GRID_SIZE + GRID_SIZE - 1, y * GRID_SIZE + i, WHITE); // right
        }
    }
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
}

static void nextEntity() {
    selectedEntity++;
    if (selectedEntity > ENTITY_CRUSHER) {
        selectedEntity = ENTITY_NONE;
    }
}

static void updateSelectedEntity() {
    if (chgame.justPressed(A_BUTTON)) {
        if (getEntityAt(cursorX, cursorY) && getEntityAt(cursorX, cursorY)->type == selectedEntity) {
            actionEntity(entitiesMap[cursorX][cursorY]);
        } else {
            placeEntity(cursorX, cursorY, selectedEntity); // 0 as a placeholder for direction
        }
    }
    if (chgame.justPressed(B_BUTTON)) {
        removeEntity(cursorX, cursorY);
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
    default:
        return "Unknown";
    }
}

static void drawBar() {
    const int top = 128 - UI_BAR_HEIGHT;
    gfx_fillRect(0, top, 128, UI_BAR_HEIGHT, INK);
    // text vertically centred in the bar; + gfx_fontBaseline() turns the top edge into the baseline
    const int textY = top + (UI_BAR_HEIGHT - gfx_fontBaseline()) / 2 + gfx_fontBaseline();
    gfx_text(3, textY, mapTileName(getTileAt(cursorX, cursorY)), WHITE); // name of selected cell
    gfx_text(64, textY, entityName(selectedEntity), WHITE);              // selected entity
}

void initUi() {
    selectedEntity = ENTITY_CONVEYOR; // Start with conveyor selected
}

void updateUi() {
    updateCursor();
    updateSelectedEntity();
}

void drawUi() {
    highlightCell(cursorX, cursorY);
    drawBar();
}
