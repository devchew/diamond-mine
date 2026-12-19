#include <CHGame.h>
#include <fonts/CHGfx_Tiny3x5.h>
#include "config.h"
#include "src/entities/Entity.h"
#include "src/map/Map.h"
#include "src/ui/Ui.h"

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
    pal::tick();

    gfx_wait(); // the last frame has gone out: draw the next
    pal::commit();
    gfx_clear(INK);
    drawMap();
    drawEntities();
    drawUi();
    gfx_flushAsync(); // sent by DMA while the next frame's logic runs
}
