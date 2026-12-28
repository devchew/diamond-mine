#include "Dialog.h"
#include "../../config.h"
#include "../game/Sounds.h"
#include "../sprites/ui.h"

#define DIALOG_QUEUE 8
#define TOAST_FRAMES 60 // drawn ones, 30 a second

struct Message {
    const char *title;
    const char *text;
};

static Message queue[DIALOG_QUEUE];
static uint8_t queueHead = 0, queueCount = 0;
static uint8_t openedAt = 0; // frames since the message showed: A only closes it after a moment

static const char *toastText = nullptr;
static uint8_t toastFrames = 0;

void dialogPush(const char *title, const char *text) {
    if (queueCount == DIALOG_QUEUE) {
        return; // full: drop it rather than lose an older one
    }
    queue[(queueHead + queueCount) % DIALOG_QUEUE] = {title, text};
    if (queueCount == 0) {
        openedAt = 0;
        sfx(Sfx::Message);
    }
    queueCount++;
}

void dialogClear() {
    queueHead = queueCount = 0;
    toastFrames = 0;
}

bool dialogActive() {
    return queueCount > 0;
}

void updateDialog() {
    if (queueCount == 0) {
        return;
    }
    if (openedAt < 20) {
        openedAt++; // a press meant for the game does not close it at once
        return;
    }
    if (chgame.justPressed(BTN_TURN)) {
        queueHead = (queueHead + 1) % DIALOG_QUEUE;
        queueCount--;
        sfx(Sfx::Pick);
        openedAt = 0;
    }
}

void drawDialog() {
    if (queueCount == 0) {
        return;
    }
    const Message &m = queue[queueHead];
    // Nearly the whole screen, in the built-in 5x7 font: 19 characters a line, up to 7 lines
    // (DIALOG_COLS x DIALOG_ROWS). Only the footer stays in the game's small font.
    const int x = 2, y = 9, w = 124, h = 88;           // ends above the hotbar
    gfx_fillRoundRect(x + 2, y + 2, w, h, 3, C_BLACK); // shadow
    gfx_fillRoundRect(x, y, w, h, 3, C_DARK_BLUE);
    gfx_roundRect(x, y, w, h, 3, C_GOLD);
    gfx_fillRect(x + 1, y + 1, w - 2, 10, C_DARK_EARTH);
    const GFXfont *gameFont = gfx_font();
    gfx_setFont(nullptr); // built-in 5x7: y is the top of the glyphs
    gfx_text(x + 4, y + 2, m.title, C_GOLD);
    gfx_text(x + 4, y + 15, m.text, C_WHITE);
    gfx_setFont(gameFont);

    // "A Next" / "A OK" in the corner
    const char *more = queueCount > 1 ? "Next" : "OK";
    int tw = gfx_textWidth(more);
    gfx_blit(SPR_BTN_SECONDARY, x + w - tw - 22, y + h - 12, SPR_BTN_W, SPR_BTN_H, SPRITE_TRANSPARENT);
    gfx_text(x + w - tw - 5, y + h - 4, more, C_GOLD);
}

void dialogToast(const char *text) {
    toastText = text;
    toastFrames = TOAST_FRAMES;
}

void drawToast() {
    if (toastFrames == 0 || !toastText) {
        return;
    }
    toastFrames--;
    int w = gfx_textWidth(toastText);
    int x = (128 - w) / 2;
    gfx_fillRect(x - 3, 10, w + 6, 9, C_RED);
    gfx_text(x, 17, toastText, C_WHITE);
}
