#include <CHGame.h>
#include <fonts/CHGfx_Tiny3x5.h>
#include "config.h"
#include "src/entities/Entity.h"
#include "src/map/Map.h"
#include "src/ui/Ui.h"

void testEntityMap() {
    // Test placing entities on the map: drill -> belt -> crusher -> belt up into the ramp at (5, 1)
    placeEntity(2, 2, ENTITY_DRILL);
    placeEntity(3, 2, ENTITY_CONVEYOR);
    placeEntity(4, 2, ENTITY_CRUSHER);
    placeEntity(5, 2, ENTITY_CONVEYOR);
    for (int i = 0; i < 3; i++) {
        actionEntity(entitiesMap[5][2]); // right -> up
    }
}

void setup() {
    chgame.boot();                  // buttons; START held 3 s goes back to the menu
    gfx_begin(GFX_DIV2, GFX_12BPP); // the panel: 128x128, 16 colours on screen
    pal::init(SPRITE_PALETTE);      // our palette, sprites/diamond-mine.hex (0 black, 1 white)
    gfx_setFont(&CHGfx_Tiny3x5);    // default font: 3x5 pixels, y of gfx_text is the baseline
    initMap();
    initEntities();
    initUi();
    chgame.setFrameRate(60);
    testEntityMap();
}

void loop() {
    if (!chgame.nextFrame())
        return; // 60 times a second
    chgame.pollButtons();

    updateUi();
    updateEntities();
    updateMap();
    pal::tick();

    gfx_wait(); // the last frame has gone out: draw the next
    pal::commit();
    gfx_clear(INK);
    drawMap();
    drawEntities();
    drawUi();
    gfx_flushAsync(); // sent by DMA while the next frame's logic runs
}
