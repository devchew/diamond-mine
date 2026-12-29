#include "Widgets.h"
#include "../sprites/ui.h"

void bigText(int x, int y, const char *s, uint8_t c) {
    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr);
    gfx_text(x, y, s, c);
    gfx_setFont(gameFont);
}

void drawStar(int x, int y, bool on) {
    static const uint8_t ROWS[7] = {0x08, 0x08, 0x7F, 0x3E, 0x1C, 0x36, 0x22};
    for (uint8_t j = 0; j < 7; j++) {
        for (uint8_t i = 0; i < 7; i++) {
            if (ROWS[j] & (1 << i)) {
                gfx_pixel(x + i, y + j, on ? C_GOLD : C_STONE);
            }
        }
    }
}

void drawPage(const char *title) {
    gfx_fillRect(0, 0, 128, 128, C_DARK_BLUE);
    gfx_fillRect(0, 0, 128, 11, C_DARK_EARTH);
    bigText(4, 2, title, C_GOLD);
}

void drawPageButtons(const char *primary, const char *secondary) {
    gfx_fillRect(0, 116, 128, 12, C_STONE);
    gfx_blit(SPR_BTN_PRIMARY, 1, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    gfx_text(18, 124, primary, C_WHITE);
    if (secondary) {
        gfx_blit(SPR_BTN_SECONDARY, 56, 117, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
        gfx_text(73, 124, secondary, C_WHITE);
    }
}
