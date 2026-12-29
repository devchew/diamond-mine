#pragma once
#include <stdint.h>

// ATMlib (Arduboy Tracker Music, by TEAM a.r.g., Davey Taylor and Joeri Gantois; BSD-3, LICENSE.ATMlib)
// ported to the CHGame: four voices - a 25% pulse, a square, a triangle and noise - mixed in software,
// with a fifth for the sound effects. Songs are in ATMlib's own (version 1) format.
// It takes the buzzer's timer (TIM2 on Rev1, TIM1 on Rev0) for the PWM and TIM3 for the samples, so
// the CHGame library's own sound (chgame/Audio.h) must not be used with it.
// 1: every command of ATMlib, for songs from a tracker. 0 leaves out arpeggio, note cut, glissando and
// noise retrigger, which scripts/song.py does not write, to save flash: a song must not use them then.
#ifndef ATM_ALL_COMMANDS
#define ATM_ALL_COMMANDS 0
#endif

namespace atm {

// A sound effect is a list of steps, in the format of the CHGame library's. In a .cpp:
//   ATM_STEPS(BUY) = {ATM_STEP(3140, 0, 24), ATM_REST(10), ATM_STEP(4180, 0, 60)};
//   static const atm::Effect SOUNDS[] = {ATM_EFFECT(BUY, 1)};
struct Step {
    uint8_t hz, endHz, ms; // in units of 20 Hz, 20 Hz and 2 ms
};
struct Effect {
    const Step *steps;
    uint8_t n;
    uint8_t flags; // the priority, 0-15, and the flags below
};
enum : uint8_t {
    SOFT = 0x10,  // quieter
    NOISE = 0x40, // noise in place of a tone, the brighter the higher its Hz
};

// Hz (up to 5100), the Hz it sweeps to or 0, and ms (up to 510).
#define ATM_STEP(hz, end, ms) {(uint8_t)(((hz) + 10) / 20), (uint8_t)(((end) + 10) / 20), (uint8_t)(((ms) + 1) / 2)}
#define ATM_REST(ms) {0, 0, (uint8_t)(((ms) + 1) / 2)}
// The section keeps a short list in flash: the core's link script would copy it to RAM.
#define ATM_STEPS(name) static const atm::Step name[] __attribute__((section(".rodata.atm." #name)))
#define ATM_EFFECT(steps, flags) {steps, (uint8_t)(sizeof(steps) / sizeof((steps)[0])), (uint8_t)(flags)}

void begin(const Effect *effects);
void setOn(bool on); // off: silent, effects refused, the song held where it is
bool on();

void play(const uint8_t *song); // from the start
void stop();

void sfx(uint8_t id); // dropped while an effect of higher priority plays

} // namespace atm
