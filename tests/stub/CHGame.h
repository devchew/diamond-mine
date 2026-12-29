// Just enough of CHGame to build the machines, the map and the game on a computer: nothing is drawn.
#pragma once
#include <stdint.h>
#include <stdio.h>

struct GFXfont;
#define A_BUTTON 1
#define B_BUTTON 2
struct ChGameStub {
    uint32_t frameCount = 0;
};
extern ChGameStub chgame;

inline void gfx_blit(const uint8_t *, int, int, int, int, int) {}
inline void gfx_fillRect(int, int, int, int, int) {}
inline void gfx_hline(int, int, int, int) {}
inline void gfx_dither(int, int, int, int, int, int) {}
inline void gfx_setClip(int, int, int, int) {}
inline void gfx_resetClip() {}
inline int gfx_textWidth(const char *) { return 0; }
inline void gfx_text(int, int, const char *, int) {}
uint8_t *gfx_chunkScratch(); // tests/card.cpp has one
inline char *fmtStr(char *p, const char *s) {
    while (*s) {
        *p++ = *s++;
    }
    *p = 0;
    return p;
}
inline char *fmtInt(char *p, int32_t v) { return p + snprintf(p, 12, "%d", (int)v); }
inline char *fmtTime(char *p, uint16_t) { return p; }
