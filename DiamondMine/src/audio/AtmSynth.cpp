// The synth and the track player of ATMlib. Copyright (c) 2016 - 2018, TEAM a.r.g., Davey Taylor,
// Joeri Gantois. BSD 3-Clause: see LICENSE.ATMlib. Changed for the CHGame: C++ in place of the AVR
// assembly, voices that rest at 0 rather than mid-scale (no current through a silent buzzer), and a
// voice for the effects.
#include <Arduino.h>
#include <string.h>
#include <chgame/RamFunc.h>
#include "AtmSynth.h"

namespace atm {

#define SAMPLE_HZ 15625 // half the Arduboy's: light enough for an emulator on a small computer
#define NOTE_STEP 2     // so a note's phase goes twice as far a sample, for the Arduboy's pitch
#define PWM_TOP 511     // 94 kHz, far above hearing
#define SAMPLES_PER_MS 16
#define TEMPO_BASE (SAMPLE_HZ / 2) // samples a tick = this / tempo, so a tempo of 25 is 50 ticks a second

#define SFX_LEVEL 300 // of PWM_TOP; a music voice is at most 126
#define SFX_LEVEL_SOFT 110

// ---- The buzzer's pin ----

#if defined(ARDUINO_CHGAME_REV1)
#define PWM_TIMER TIM2 // channel 2 on PA1
static void initPin() {
    RCC->APB2PCENR |= RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOA;
    RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
    AFIO->PCFR1 = AFIO->PCFR1 & ~(7u << 18);
}
static void connectPin() {
    GPIOA->CFGLR = (GPIOA->CFGLR & ~(15u << 4)) | (11u << 4); // alternate-function push-pull
}
#else
#define PWM_TIMER TIM1 // channel 2 on PB10
extern "C" volatile uint32_t CFGHR_tmpB; // GPIOB CFGHR is write-only: go through the core's shadow
static void initPin() {
    RCC->APB2PCENR |= RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOB | RCC_APB2Periph_TIM1;
    AFIO->PCFR1 = (AFIO->PCFR1 & ~(7u << 15)) | (1u << 15);
}
static void connectPin() {
    uint32_t v = (CFGHR_tmpB & ~(15u << 8)) | (11u << 8);
    CFGHR_tmpB = v;
    GPIOB->CFGHR = v;
}
#endif

static void initTimers() {
    initPin();
    PWM_TIMER->CTLR1 = 0;
    PWM_TIMER->PSC = 0;
    PWM_TIMER->ATRLR = PWM_TOP;
    PWM_TIMER->CH2CVR = 0;       // low: the pin must never rest high
    PWM_TIMER->CHCTLR1 = 0x6800; // channel 2: PWM 1, preloaded
    PWM_TIMER->BDTR = 0x8000;    // outputs on
    PWM_TIMER->CCER = 0x10;      // channel 2 alone
    PWM_TIMER->SWEVGR = 1;
    PWM_TIMER->CTLR1 = 0x81;
    connectPin();

    RCC->APB1PCENR |= RCC_APB1Periph_TIM3;
    TIM3->CTLR1 = 0;
    TIM3->PSC = 0;
    TIM3->ATRLR = F_CPU / SAMPLE_HZ - 1;
    TIM3->SWEVGR = 1;
    TIM3->INTFR = 0;
    TIM3->DMAINTENR = 1; // the update interrupt
    // A sample every 64 us, on time: the display's interrupt (it converts whole rows for the DMA) and
    // USB's can take longer than that, so they must let this one in. Bit 7 is what decides who may.
    NVIC_SetPriority(DMA1_Channel3_IRQn, 0x80);
    NVIC_SetPriority(USBFS_IRQn, 0x80);
    NVIC_SetPriority(TIM3_IRQn, 0);
    NVIC_EnableIRQ(TIM3_IRQn);
}

// ---- Track player ----

struct Osc {
    uint8_t vol;
    uint16_t freq; // added to the phase each sample; the noise's shift register
    uint16_t phase;
};
static Osc osc[4];

// The frequency of note 0 (silence) .. 63: ATMlib's table, from its top full octave.
static uint16_t noteFreq(int note) {
    static const uint16_t OCTAVE[12] = {4186, 4435, 4699, 4978, 5274, 5588, 5920, 6272, 6645, 7040, 7459, 7902};
    if (note <= 0) {
        return 0;
    }
    note = note > 63 ? 62 : note - 1;
    return OCTAVE[note % 12] * 2 >> (5 - note / 12);
}
#define MAX_FREQ 9397
#define MAX_VOL 63
#define STACK 7
#define FOREVER 0xFFFF

struct Channel {
    const uint8_t *ptr;
    uint16_t stackPointer[STACK];
    uint8_t stackCounter[STACK];
    uint8_t stackTrack[STACK];
    uint8_t stackIndex;
    uint8_t repeatPoint;
    uint16_t delay;
    uint8_t counter, track;
    uint8_t note, vol;
    uint16_t freq;
    int8_t slide;                            // volume or frequency
    uint8_t slideConfig, slideCount;         // [7] no limits, [6] frequency, [5:0] ticks between steps
    uint8_t arpNotes, arpTiming, arpCount;   // notes 0xFF: note cut
    uint8_t retrigConfig, retrigCount;       // noise; the count also holds the volume notes start at
    int8_t transpose;
    uint8_t treviDepth, treviConfig, treviCount; // tremolo, or vibrato with [6] of the config
    uint8_t glisConfig, glisCount;
};
static Channel channels[4];
static const uint8_t *trackList, *trackBase;
static uint8_t tempo;
static uint8_t active; // a bit per channel still going
static uint16_t tickSamples, tickLeft;
static uint8_t tickChannel; // the channel whose turn it is in this tick, 4 = all done
static volatile bool playing = false;

static const uint8_t *trackPointer(uint8_t track) {
    return trackBase + (trackList[track * 2] | trackList[track * 2 + 1] << 8); // not aligned
}

static int clampTo(int v, int max) {
    return v < 0 ? 0 : v > max ? max
                               : v;
}

static uint16_t readVle(const uint8_t *&p) {
    uint16_t q = 0;
    uint8_t d;
    do {
        d = *p++;
        q = q << 7 | (d & 0x7F);
    } while (d & 0x80);
    return q;
}

static void setTempo(uint8_t t) {
    tempo = t ? t : 1;
    tickSamples = TEMPO_BASE / tempo;
}

static void runEffects(Channel &ch, Osc &o) {
#if ATM_ALL_COMMANDS
    if (ch.retrigConfig) {
        if (ch.retrigCount >= (ch.retrigConfig & 3)) {
            o.freq = noteFreq(ch.retrigConfig >> 2);
            ch.retrigCount = 0;
        } else {
            ch.retrigCount++;
        }
    }
    if (ch.glisConfig) {
        if (ch.glisCount >= (ch.glisConfig & 0x7F)) {
            int n = ch.note + (ch.glisConfig & 0x80 ? -1 : 1);
            ch.note = n < 1 ? 1 : n > 63 ? 63
                                         : n;
            ch.freq = noteFreq(ch.note);
            ch.glisCount = 0;
        } else {
            ch.glisCount++;
        }
    }
#endif
    if (ch.slide) {
        if (!ch.slideCount) {
            bool isFreq = ch.slideConfig & 0x40;
            int v = (isFreq ? ch.freq : ch.vol) + ch.slide;
            if (!(ch.slideConfig & 0x80)) {
                v = clampTo(v, isFreq ? MAX_FREQ : MAX_VOL);
            }
            if (isFreq) {
                ch.freq = v;
            } else {
                ch.vol = v;
            }
        }
        if (ch.slideCount++ >= (ch.slideConfig & 0x3F)) {
            ch.slideCount = 0;
        }
    }
#if ATM_ALL_COMMANDS
    if (ch.arpNotes && ch.note) {
        if ((ch.arpCount & 0x1F) < (ch.arpTiming & 0x1F)) {
            ch.arpCount++;
        } else {
            uint8_t phase = ch.arpCount & 0xE0;
            bool cut = ch.arpNotes == 0xFF;
            phase = phase == 0 ? 0x20 : phase == 0x20 && !(ch.arpTiming & 0x40) && !cut ? 0x40
                                                                                        : 0;
            ch.arpCount = phase;
            int n = ch.note;
            if (phase) {
                n = cut ? 0 : n + (ch.arpNotes >> 4);
            }
            if (phase == 0x40) {
                n += ch.arpNotes & 0x0F;
            }
            ch.freq = noteFreq(n ? n + ch.transpose : 0);
        }
    }
#endif
    if (ch.treviDepth) {
        bool isFreq = ch.treviConfig & 0x40;
        int v = isFreq ? ch.freq : ch.vol;
        v = clampTo(ch.treviCount & 0x80 ? v + ch.treviDepth : v - ch.treviDepth, isFreq ? MAX_FREQ : MAX_VOL);
        if (isFreq) {
            ch.freq = v;
        } else {
            ch.vol = v;
        }
        if ((ch.treviCount & 0x1F) < (ch.treviConfig & 0x1F)) {
            ch.treviCount++;
        } else {
            ch.treviCount = ch.treviCount & 0x80 ? 0 : 0x80;
        }
    }
}

// 0x40 .. 0x9F: the effect commands.
static void setupEffect(Channel &ch, uint8_t n, uint8_t fx) {
    const uint8_t *&p = ch.ptr;
    switch (fx) {
    case 0: // volume
        ch.vol = ch.retrigCount = *p++;
        break;
    case 1: // volume / frequency slide
    case 4:
        ch.slide = *p++;
        ch.slideConfig = fx == 1 ? 0 : 0x40;
        break;
    case 2: // the same with a config
    case 5:
        ch.slide = *p++;
        ch.slideConfig = *p++;
        break;
    case 3:
    case 6:
        ch.slide = 0;
        break;
#if ATM_ALL_COMMANDS
    case 7: // arpeggio
        ch.arpNotes = *p++;
        ch.arpTiming = *p++;
        break;
    case 8:
    case 21: // note cut off
        ch.arpNotes = 0;
        break;
    case 9: // noise retrigger
        ch.retrigConfig = *p++;
        break;
    case 10:
        ch.retrigConfig = 0;
        break;
#endif
    case 11: // transposition: add, set, off
        ch.transpose += *p++;
        break;
    case 12:
        ch.transpose = *p++;
        break;
    case 13:
        ch.transpose = 0;
        break;
    case 14: // tremolo, vibrato
    case 16:
        ch.treviDepth = *p++;
        ch.treviConfig = *p++ + (fx == 14 ? 0 : 0x40);
        break;
    case 15:
    case 17:
        ch.treviDepth = 0;
        break;
#if ATM_ALL_COMMANDS
    case 18: // glissando
        ch.glisConfig = *p++;
        break;
    case 19:
        ch.glisConfig = 0;
        break;
    case 20: // note cut
        ch.arpNotes = 0xFF;
        ch.arpTiming = *p++;
        break;
#endif
    case 92: // tempo: add, set
        setTempo(tempo + *p++);
        break;
    case 93:
        setTempo(*p++);
        break;
    case 94: // where each channel goes on once all have stopped
        for (Channel &c : channels) {
            c.repeatPoint = *p++;
        }
        break;
    case 95: // stop the channel
        active &= ~(1 << n);
        ch.vol = 0;
        ch.delay = FOREVER;
        break;
    }
}

static void runCommand(Channel &ch, uint8_t n) {
    uint8_t cmd = *ch.ptr++;
    if (cmd < 64) { // note, 0 = off
        ch.note = cmd ? cmd + ch.transpose : 0;
        ch.freq = noteFreq(ch.note);
        if (!ch.slideConfig) {
            ch.vol = ch.retrigCount;
        }
        if (ch.arpTiming & 0x20) {
            ch.arpCount = 0;
        }
    } else if (cmd < 160) {
        setupEffect(ch, n, cmd - 64);
    } else if (cmd < 224) {
        ch.delay = cmd - 159;
    } else if (cmd == 224) {
        ch.delay = readVle(ch.ptr) + 65;
    } else if (cmd == 252 || cmd == 253) { // call a track, once or repeatedly
        uint8_t count = cmd == 252 ? 0 : *ch.ptr++;
        uint8_t track = *ch.ptr++;
        if (track != ch.track && ch.stackIndex < STACK) {
            ch.stackCounter[ch.stackIndex] = ch.counter;
            ch.stackTrack[ch.stackIndex] = ch.track;
            ch.stackPointer[ch.stackIndex] = ch.ptr - trackBase;
            ch.stackIndex++;
            ch.track = track;
        }
        ch.counter = count;
        ch.ptr = trackPointer(ch.track);
    } else if (cmd == 254) { // return, or once more
        if (ch.counter > 0 || ch.stackIndex == 0) {
            if (ch.counter) {
                ch.counter--;
            }
            ch.ptr = trackPointer(ch.track);
        } else {
            ch.stackIndex--;
            ch.ptr = trackBase + ch.stackPointer[ch.stackIndex];
            ch.counter = ch.stackCounter[ch.stackIndex];
            ch.track = ch.stackTrack[ch.stackIndex];
        }
    } else if (cmd == 255) { // embedded data
        uint16_t skip = readVle(ch.ptr);
        ch.ptr += skip;
    }
}

// ATMlib leaves ch.track as it was, so that a channel calling the track of that number (0 at first)
// takes it for a repeat of its own and never comes back.
static void startTrack(Channel &ch, uint8_t track) {
    ch.track = track;
    ch.ptr = trackPointer(track);
    ch.delay = 0;
}

static void silenceSong() {
    playing = false;
    for (Osc &o : osc) {
        o.vol = 0;
    }
}

// A tick of one channel. The mixer runs one a sample: all four at once would make it late.
static void __attribute__((noinline)) tick(uint8_t n) {
    Channel &ch = channels[n];
    runEffects(ch, osc[n]);
    while (ch.delay == 0) {
        runCommand(ch, n);
    }
    if (ch.delay != FOREVER) {
        ch.delay--;
    }
    if (n < 3) {
        osc[n].freq = ch.freq;
        osc[n].vol = ch.vol;
        return;
    }
    osc[n].vol = ch.vol >> 1; // the noise: half the volume, no pitch
    if (active) {
        return;
    }
    uint8_t repeat = 0;
    for (Channel &ch : channels) {
        repeat |= ch.repeatPoint;
    }
    if (!repeat) {
        silenceSong();
        return;
    }
    for (Channel &ch : channels) {
        startTrack(ch, ch.repeatPoint);
    }
    active = 0x0F;
}

// ---- Effects: audio::Step lists, as the library plays them ----

static const audio::Effect *effects;
static const audio::Step *volatile fxSteps = nullptr;
static uint8_t fxCount, fxIndex, fxFlags;
static uint16_t fxTime;
static uint16_t fxFreq, fxPhase, fxLevel; // level 0: a rest, or nothing playing
static uint16_t fxNoise = 1;
static int8_t msSamples = 1;

static void __attribute__((noinline)) sfxTick() {
    if (!fxSteps) {
        fxLevel = 0;
        return;
    }
    const audio::Step &st = fxSteps[fxIndex];
    int hz = st.hz * 20, ms = st.ms * 2;
    if (hz && st.endHz) {
        hz += (st.endHz * 20 - hz) * fxTime / ms;
    }
    fxFreq = (uint32_t)hz * 4295 >> 10; // * 65536 / SAMPLE_HZ
    fxLevel = !hz ? 0 : fxFlags & audio::SOFT ? SFX_LEVEL_SOFT
                                              : SFX_LEVEL;
    if (++fxTime >= ms) {
        fxTime = 0;
        if (++fxIndex >= fxCount) {
            fxSteps = nullptr;
        }
    }
}

// The next sample of a square wave, high while its phase is at or above highFrom. One that falls on
// an edge gets the level in between, or notes would sound rough at so few samples a cycle.
static inline __attribute__((always_inline)) uint32_t square(uint16_t &phase, uint32_t step, uint32_t level, uint16_t highFrom) {
    bool wasHigh = phase >= highFrom;
    phase += step;
    bool high = phase >= highFrom;
    if (wasHigh == high) {
        return high ? level : 0;
    }
    uint32_t part = level * (high ? phase - highFrom : phase) / step; // the time since the edge
    return high ? part : level - part;
}

static inline __attribute__((always_inline)) uint32_t sfxSample() {
    if (!(fxFlags & ATM_NOISE)) {
        return square(fxPhase, fxFreq, fxLevel, 0x8000);
    }
    uint16_t before = fxPhase;
    fxPhase += fxFreq;
    if ((before ^ fxPhase) & 0x8000) {
        fxNoise = fxNoise << 1 | ((fxNoise >> 15 ^ fxNoise >> 13 ^ fxNoise >> 12 ^ fxNoise >> 10) & 1);
    }
    return fxNoise & 1 ? fxLevel : 0;
}

// ---- The mixer: one sample. In RAM, where code runs about three times faster than in flash. ----

extern "C" void TIM3_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
extern "C" RAMFUNC(atmMixer) void TIM3_IRQHandler(void) {
    TIM3->INTFR = 0;
    uint32_t out = 0;
    if (playing) {
        Osc &triangle = osc[2], &noise = osc[3];
        out += square(osc[0].phase, osc[0].freq * NOTE_STEP, osc[0].vol * 2, 0xC000); // the 25% pulse
        out += square(osc[1].phase, osc[1].freq * NOTE_STEP, osc[1].vol * 2, 0x8000);
        triangle.phase += triangle.freq * NOTE_STEP;
        uint32_t t = triangle.phase >> 8;
        out += (t & 0x80 ? 255 - t : t) * triangle.vol >> 6;
        uint32_t r = noise.freq << 1;
        noise.freq = r | ((r >> 15 ^ r >> 14) & 1);
        if (noise.freq & 0x8000) {
            out += noise.vol * 2;
        }
        if (--tickLeft == 0) {
            tickLeft = tickSamples;
            tickChannel = 0;
        }
    }
    msSamples--;
    if (playing && tickChannel < 4) {
        tick(tickChannel++);
    } else if (msSamples <= 0) { // after the channels, if it is due with them
        msSamples += SAMPLES_PER_MS;
        sfxTick();
    }
    if (fxLevel) {
        out += sfxSample();
    }
    PWM_TIMER->CH2CVR = out < PWM_TOP ? out : PWM_TOP;
}

// ---- What the game calls ----

static bool enabled = false;

void begin(const audio::Effect *e) {
    effects = e;
    initTimers();
    setOn(true);
}

void setOn(bool on) {
    enabled = on;
    TIM3->CTLR1 = on ? 0x81 : 0;
    if (!on) {
        fxSteps = nullptr;
        fxLevel = 0;
        PWM_TIMER->CH2CVR = 0;
    }
}

bool on() {
    return enabled;
}

void stop() {
    __disable_irq();
    silenceSong();
    __enable_irq();
}

void play(const uint8_t *song) {
    __disable_irq();
    memset(channels, 0, sizeof(channels));
    osc[3].freq = 1; // the shift register must not be 0
    setTempo(25);
    tickLeft = 1;
    tickChannel = 4;
    active = 0x0F;
    uint8_t trackCount = *song++;
    trackList = song;
    const uint8_t *entries = song + trackCount * 2;
    trackBase = entries + 4;
    for (uint8_t n = 0; n < 4; n++) {
        startTrack(channels[n], entries[n]);
    }
    playing = true;
    __enable_irq();
}

void sfx(uint8_t id) {
    const audio::Effect &e = effects[id];
    if (!enabled || (fxSteps && (e.flags & 15) < (fxFlags & 15))) {
        return;
    }
    __disable_irq();
    fxSteps = e.steps;
    fxCount = e.n;
    fxFlags = e.flags;
    fxIndex = 0;
    fxTime = 0;
    msSamples = 1; // from the next sample
    __enable_irq();
}

} // namespace atm
