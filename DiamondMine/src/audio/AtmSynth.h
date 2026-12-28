#pragma once
#include <chgame/Audio.h> // audio::Step, audio::Effect and the AUDIO_* macros; its player is not used
#include <stdint.h>

// ATMlib (Arduboy Tracker Music, by TEAM a.r.g., Davey Taylor and Joeri Gantois; BSD-3, LICENSE.ATMlib)
// ported to the CHGame: four voices - a 25% pulse, a square, a triangle and noise - mixed in software,
// with a fifth for the sound effects. Songs are in ATMlib's own (version 1) format.
// It takes the buzzer's timer (TIM2 on Rev1, TIM1 on Rev0) for the PWM and TIM3 for the samples, so
// the library's audio::sfx() and audio::music() must not be used with it.
// 1: every command of ATMlib, for songs from a tracker. 0 leaves out arpeggio, note cut, glissando and
// noise retrigger, which scripts/song.py does not write, to save flash: a song must not use them then.
#ifndef ATM_ALL_COMMANDS
#define ATM_ALL_COMMANDS 0
#endif

namespace atm {

void begin(const audio::Effect *effects);
void setOn(bool on); // off: silent, effects refused, the song held where it is
bool on();

void play(const uint8_t *song); // from the start
void stop();

#define ATM_NOISE 0x40 // an effect flag, with audio::SOFT: noise, the brighter the higher its Hz
void sfx(uint8_t id);  // dropped while an effect of higher priority plays

} // namespace atm
