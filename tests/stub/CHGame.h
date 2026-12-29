// Just enough of CHGame to build the machines, the map and the game on a computer: nothing is drawn.
#pragma once
#include <stdint.h>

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
inline char *fmtInt(char *p, int32_t) { return p; }
inline char *fmtTime(char *p, uint16_t) { return p; }
