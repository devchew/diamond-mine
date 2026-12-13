#include <CHGame.h>
#include "config.h"
#include "src/entities/Entity.h"

void highlightCell(int x, int y) {
    gfx_rect(x * GRID_SIZE, y * GRID_SIZE, GRID_SIZE, GRID_SIZE, WHITE);
}

uint8_t cursorX = 0;
uint8_t cursorY = 0;

void updateCursor() {
    // Update cursor position based on button input
    if (chgame.justPressed(UP_BUTTON)) {
        // Move cursor up
        cursorY = (cursorY > 0) ? cursorY - 1 : GRID_SIZE - 1;
    }
    if (chgame.justPressed(DOWN_BUTTON)) {
        // Move cursor down
        cursorY = (cursorY < GRID_SIZE - 1) ? cursorY + 1 : 0;
    }
    if (chgame.justPressed(LEFT_BUTTON)) {
        // Move cursor left
        cursorX = (cursorX > 0) ? cursorX - 1 : GRID_SIZE - 1;
    }
    if (chgame.justPressed(RIGHT_BUTTON)) {
        // Move cursor right
        cursorX = (cursorX < GRID_SIZE - 1) ? cursorX + 1 : 0;
    }
}

#define MAP_EMPTY 0
#define MAP_STONE 1
#define MAP_IRON 2

uint8_t base_map[GRID_SIZE][MAP_MAX_HEIGHT];

void initMap() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            base_map[i][j] = MAP_EMPTY;
        }
    }
    // Place some stones and iron randomly
    base_map[3][3] = MAP_STONE;
    base_map[5][5] = MAP_IRON;
    base_map[7][2] = MAP_STONE;
    base_map[10][10] = MAP_IRON;
}

uint8_t mapTileColor(uint8_t tileType) {
    switch (tileType) {
    case MAP_EMPTY:
        return FELT; // Color for empty space
    case MAP_STONE:
        return NAVY; // Color for stone
    case MAP_IRON:
        return SILVER; // Color for iron
    default:
        return FELT; // Default color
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

void drawMap() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {

            gfx_blit(SPR_TILES[base_map[i][j]], i * GRID_SIZE, j * GRID_SIZE, GRID_SIZE, GRID_SIZE, -1);
        }
    }
}

void drawBar() {
    gfx_fillRect(0, 128 - 16, 128, 16, INK); // Draw a white bar at the bottom
    // name of selected cell
    char buffer[20];
    switch (base_map[cursorX][cursorY]) {
    case MAP_EMPTY:
        sprintf(buffer, "Empty");
        break;
    case MAP_STONE:
        sprintf(buffer, "Stone");
        break;
    case MAP_IRON:
        sprintf(buffer, "Iron");
        break;
    default:
        sprintf(buffer, "Unknown");
        break;
    }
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

void setup() {
    chgame.boot();                  // buttons; START held 3 s goes back to the menu
    gfx_begin(GFX_DIV2, GFX_12BPP); // the panel: 128x128, 16 colours on screen
    pal::init(SPRITE_PALETTE);      // our palette, sprites/diamond-mine.hex (0 black, 1 white)
    initMap();
    initEntities();
    chgame.setFrameRate(60);
    selectedEntity = ENTITY_CONVEYOR; // Start with conveyor selected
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
