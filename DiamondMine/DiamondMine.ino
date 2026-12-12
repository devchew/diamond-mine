#include <CHGame.h>
#include <sprites.h>

// Sprites by type: SPR_TILES[MAP_*], SPR_MACHINES[ENTITY_* - 1].
static const uint8_t *const SPR_TILES[] = { SPR_EMPTY, SPR_STONE, SPR_IRON };
static const uint8_t *const SPR_MACHINES[] = { SPR_CONVEYOR, SPR_DRILL, SPR_EXTRACTOR };

#define GRID_SIZE 16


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

#define MAP_MAX_HEIGHT 64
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


#define ENTITY_NONE 0
#define ENTITY_CONVEYOR 1
#define ENTITY_DRILL 2
#define ENTITY_CRUSHER 3

uint8_t entitiesMap[GRID_SIZE][MAP_MAX_HEIGHT];

void initEntities() {
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < MAP_MAX_HEIGHT; j++) {
            entitiesMap[i][j] = 0; // No entity
        }
    }
}

void placeEntity(int x, int y, uint8_t entityType) {
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        entitiesMap[x][y] = entityType;
    }
}

void removeEntity(int x, int y) {
    if (x >= 0 && x < GRID_SIZE && y >= 0 && y < MAP_MAX_HEIGHT) {
        entitiesMap[x][y] = ENTITY_NONE;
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
        placeEntity(cursorX, cursorY, selectedEntity);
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
            if (entitiesMap[i][j] != ENTITY_NONE) {
                // Draw entity sprite
                const uint8_t *sprite = SPR_MACHINES[entitiesMap[i][j] - 1];
                gfx_blit(sprite, i * GRID_SIZE, j * GRID_SIZE, GRID_SIZE, GRID_SIZE, SPRITE_TRANSPARENT);
            } else {
                // Draw base map tile
                gfx_blit(SPR_TILES[base_map[i][j]], i * GRID_SIZE, j * GRID_SIZE, GRID_SIZE, GRID_SIZE, -1);
            }        }
    }
}


void drawBar() {
    gfx_rect(0, 128 - 16, 128, 16, WHITE); // Draw a white bar at the bottom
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
    gfx_text(10, 128 - 15, buffer, WHITE);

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
    chgame.boot();                    // buttons; START held 3 s goes back to the menu
    gfx_begin(GFX_DIV2, GFX_12BPP);   // the panel: 128x128, 16 colours on screen
    pal::init(SPRITE_PALETTE);        // our palette, sprites/diamond-mine.hex (0 black, 1 white)
    initMap();
    initEntities();
    chgame.setFrameRate(60);
}


void loop() {
    if (!chgame.nextFrame()) return;  // 60 times a second
    chgame.pollButtons();

    updateCursor();
    updateSelectedEntity();
    pal::tick();
 
    gfx_wait();                       // the last frame has gone out: draw the next
    pal::commit();
    gfx_clear(INK);
    drawMap();
    highlightCell(cursorX, cursorY);
    drawBar();
    gfx_flushAsync();                 // sent by DMA while the next frame's logic runs
}