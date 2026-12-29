#include <CHGame.h>
#include <MineCore.h>
#include <fonts/CHGfx_Tiny3x5.h>
#include <mine/entities/Entity.h>
#include <mine/game/Sounds.h>
#include <mine/map/Map.h>
#include <mine/ui/Title.h>
#include "src/game/Game.h"
#include "src/game/MineCard.h"
#include "src/game/SaveGame.h"
#include "src/ui/ChallengeList.h"
#include "src/ui/MineList.h"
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
    initSounds(); // before loadGame, which may turn the sound off
    loadGame();   // the settings and the records
    openTitle("Start game");
    chgame.setFrameRate(60);
}

void loop() {
    if (!chgame.nextFrame()) { // 60 times a second
        __WFI();               // sleep until an interrupt: saves the battery, and an emulator's time
        return;
    }
    chgame.pollButtons();

    if (titleOpen()) {
        updateEntities(); // the mine behind the title
        if (updateTitle()) {
            openChallengeList(); // from the next frame
        }
    } else if (mineListOpen()) {
        updateMineList();
    } else if (challengeListOpen() && !watching) {
        updateChallengeList();
    } else {
        updateUi();
        if (!uiPaused()) {
            updateGame(uiSpeed());
        }
    }
    updateMap();
    pal::tick();
    updateLed();

    // The game runs at 60 a second but draws at 30, which leaves the time for a full mine and the sound.
    static bool drawNow = false;
    drawNow = !drawNow;
    if (!drawNow) {
        return;
    }
    gfx_wait(); // the last frame has gone out: draw the next
    if (titleOpen()) {
        drawTitle(); // no updateSave: its mine must never land in the save
        gfx_flushAsync();
        return;
    }
    updateSave(); // writes flash through CHGfx's scratch buffer: only while no flush runs
    updateCard(); // the same goes for the SD card, which shares the panel's bus
    pal::commit();
    if (mineListOpen()) {
        drawMineList();
    } else if (challengeListOpen() && !watching) {
        drawChallengeList();
    } else {
        gfx_clear(C_BLACK);
        drawMap();
        drawEntities();
        drawUi();
    }
    gfx_flushAsync(); // sent by DMA while the next frame's logic runs
}
