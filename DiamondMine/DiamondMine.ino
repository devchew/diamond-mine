#include <CHGame.h>
#include <fonts/CHGfx_Tiny3x5.h>
#include "config.h"
#include "src/entities/Entity.h"
#include "src/game/Game.h"
#include "src/game/SaveGame.h"
#include "src/map/Map.h"
#include "src/ui/Ui.h"

void setup() {
    chgame.boot();                  // buttons; START held 3 s goes back to the menu
    gfx_begin(GFX_DIV2, GFX_12BPP); // the panel: 128x128, 16 colours on screen
    pal::init(SPRITE_PALETTE);      // our palette, sprites/diamond-mine.hex (0 black, 1 white)
    // Indices 14 and 15 are FX_A / FX_B for CHGame, and pal::tick() runs them through a rainbow.
    // Ours are real colours (14 dark blue, 15 transparent): stop the cycling and put them back.
    pal::setCycling(false);
    pal::setFx(C_DARK_BLUE, SPRITE_PALETTE[C_DARK_BLUE]);
    pal::setFx(SPRITE_TRANSPARENT, SPRITE_PALETTE[SPRITE_TRANSPARENT]);
    gfx_setFont(&CHGfx_Tiny3x5);    // default font: 3x5 pixels, y of gfx_text is the baseline
    initMap();
    initEntities();
    initUi();
    if (!loadGame()) { // the saved game, or a new one
        initGame();    // after the map and the entities: the intro and the starting stock
    }
    chgame.setFrameRate(60);
}

void loop() {
    if (!chgame.nextFrame())
        return; // 60 times a second
    chgame.pollButtons();

    updateUi();
    if (!uiPaused()) {
        updateEntities();
        updateGame(); // may open a dialog: the game waits from the next frame
    }
    updateMap();
    pal::tick();

    gfx_wait(); // the last frame has gone out: draw the next
    updateSave(); // writes flash through CHGfx's scratch buffer: only while no flush runs
    pal::commit();
    gfx_clear(C_BLACK);
    drawMap();
    drawEntities();
    drawUi();
    gfx_flushAsync(); // sent by DMA while the next frame's logic runs
}
