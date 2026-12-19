#include <CHGame.h>
#include "config.h"
#include "src/entities/Entity.h"
#include "src/map/Map.h"

void highlightCell(int x, int y) {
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

uint8_t cursorX = 0;
uint8_t cursorY = 0;
uint8_t currentMapHeight = 7; // Current height of the map in cells

void updateCursor() {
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

uint8_t selectedEntity = ENTITY_NONE;

void nextEntity() {
    selectedEntity++;
    if (selectedEntity > ENTITY_CRUSHER) {
        selectedEntity = ENTITY_NONE;
    }
}

void updateSelectedEntity() {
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

void drawBar() {
    gfx_fillRect(0, 128 - 16, 128, 16, INK); // Draw a white bar at the bottom
    // name of selected cell
    char buffer[20];
    sprintf(buffer, "%s", mapTileName(getTileAt(cursorX, cursorY)));
    gfx_text(3, 128 - 15, buffer, WHITE);

    // Display selected entity
    switch (selectedEntity) {
    case ENTITY_NONE:
        sprintf(buffer, "No Entity");
        break;
    case ENTITY_CONVEYOR:
        sprintf(buffer, "Conveyor");
        break;
    case ENTITY_DRILL:
        sprintf(buffer, "Drill");
        break;
    case ENTITY_CRUSHER:
        sprintf(buffer, "Crusher");
        break;
    }
    gfx_text(64, 128 - 15, buffer, WHITE);
}

void testEntityMap() {
    // Test placing entities on the map
    placeEntity(1, 1, ENTITY_DRILL);
    placeEntity(2, 1, ENTITY_CONVEYOR);
    placeEntity(3, 1, ENTITY_CRUSHER);
    placeEntity(4, 1, ENTITY_CONVEYOR);
}

void setup() {
    chgame.boot();                  // buttons; START held 3 s goes back to the menu
    gfx_begin(GFX_DIV2, GFX_12BPP); // the panel: 128x128, 16 colours on screen
    pal::init(SPRITE_PALETTE);      // our palette, sprites/diamond-mine.hex (0 black, 1 white)
    initMap();
    initEntities();
    chgame.setFrameRate(60);
    selectedEntity = ENTITY_CONVEYOR; // Start with conveyor selected
    testEntityMap();
}

void loop() {
    if (!chgame.nextFrame())
        return; // 60 times a second
    chgame.pollButtons();

    updateCursor();
    updateSelectedEntity();
    updateEntities();
    pal::tick();

    gfx_wait(); // the last frame has gone out: draw the next
    pal::commit();
    gfx_clear(INK);
    drawMap();
    drawEntities();
    highlightCell(cursorX, cursorY);
    drawBar();
    gfx_flushAsync(); // sent by DMA while the next frame's logic runs
}
