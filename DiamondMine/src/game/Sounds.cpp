#include <Arduino.h>
#include "Sounds.h"
#include "../audio/AtmSynth.h"
#include "../audio/song.h"

// AUDIO_STEP(Hz, the Hz it sweeps to or 0, ms). The buzzer is at its best between 1 and 4 kHz.
AUDIO_STEPS(CURSOR) = {AUDIO_STEP(2100, 0, 8)};
AUDIO_STEPS(PICK) = {AUDIO_STEP(1700, 0, 16), AUDIO_STEP(2600, 0, 26)};
AUDIO_STEPS(PLACE) = {AUDIO_STEP(1500, 1000, 18), AUDIO_STEP(2400, 0, 10)};
AUDIO_STEPS(ROTATE) = {AUDIO_STEP(1800, 2400, 24)};
AUDIO_STEPS(REMOVE) = {AUDIO_STEP(2200, 1100, 44)};
AUDIO_STEPS(DENY) = {AUDIO_STEP(900, 640, 70)};
AUDIO_STEPS(OPEN) = {AUDIO_STEP(1560, 0, 24), AUDIO_STEP(2100, 0, 24), AUDIO_STEP(2640, 0, 36)};
AUDIO_STEPS(CLOSE) = {AUDIO_STEP(2640, 0, 24), AUDIO_STEP(2100, 0, 24), AUDIO_STEP(1560, 0, 36)};
AUDIO_STEPS(BUY) = {AUDIO_STEP(3140, 0, 24), AUDIO_REST(10), AUDIO_STEP(4180, 0, 60)};
AUDIO_STEPS(MESSAGE) = {AUDIO_STEP(2100, 0, 40), AUDIO_REST(20), AUDIO_STEP(2800, 0, 70)};
AUDIO_STEPS(LAND) = {AUDIO_STEP(1560, 0, 60), AUDIO_STEP(2100, 0, 60), AUDIO_STEP(2640, 0, 60), AUDIO_STEP(3140, 0, 140)};
// Noise: a crack, then a rumble dying away.
AUDIO_STEPS(BLAST) = {AUDIO_STEP(5000, 3000, 40), AUDIO_STEP(3000, 800, 160), AUDIO_STEP(800, 160, 400)};
// C E G, C - G C: a short fanfare.
AUDIO_STEPS(CONTRACT) = {AUDIO_STEP(2100, 0, 80), AUDIO_STEP(2640, 0, 80), AUDIO_STEP(3140, 0, 80), AUDIO_STEP(4180, 0, 160),
                         AUDIO_REST(30), AUDIO_STEP(3140, 0, 80), AUDIO_STEP(4180, 0, 300)};
// The long one: up through C, F and G to a high C.
AUDIO_STEPS(WIN) = {AUDIO_STEP(2100, 0, 100), AUDIO_STEP(2640, 0, 100), AUDIO_STEP(3140, 0, 100), AUDIO_STEP(4180, 0, 200), AUDIO_REST(30),
                    AUDIO_STEP(2100, 0, 100), AUDIO_STEP(2800, 0, 100), AUDIO_STEP(3520, 0, 100), AUDIO_STEP(4180, 0, 200), AUDIO_REST(30),
                    AUDIO_STEP(2340, 0, 100), AUDIO_STEP(3140, 0, 100), AUDIO_STEP(3960, 0, 100), AUDIO_STEP(4700, 0, 200), AUDIO_REST(30),
                    AUDIO_STEP(3140, 0, 80), AUDIO_REST(20), AUDIO_STEP(3140, 0, 80), AUDIO_REST(20), AUDIO_STEP(4180, 0, 500)};

// In the order of Sfx, each with its priority.
static const audio::Effect SOUNDS[] = {
    AUDIO_EFFECT(CURSOR, 0 | audio::SOFT),
    AUDIO_EFFECT(PICK, 1),
    AUDIO_EFFECT(PLACE, 1),
    AUDIO_EFFECT(ROTATE, 1),
    AUDIO_EFFECT(REMOVE, 1),
    AUDIO_EFFECT(DENY, 1),
    AUDIO_EFFECT(OPEN, 1),
    AUDIO_EFFECT(CLOSE, 1),
    AUDIO_EFFECT(BUY, 1),
    AUDIO_EFFECT(MESSAGE, 2),
    AUDIO_EFFECT(LAND, 3),
    AUDIO_EFFECT(BLAST, 3 | ATM_NOISE),
    AUDIO_EFFECT(CONTRACT, 4),
    AUDIO_EFFECT(WIN, 5),
};
static_assert(sizeof(SOUNDS) / sizeof(SOUNDS[0]) == (int)Sfx::COUNT, "a sound for every Sfx");

static bool musicEnabled = true;

void initSounds() {
    pinMode(PIN_LED, OUTPUT);
    atm::begin(SOUNDS);
    atm::play(SONG);
}

void sfx(Sfx s) {
    atm::sfx((uint8_t)s);
}

// The library's audio::led() would bring its whole player along.
static uint8_t ledFrames = 0;

void blinkLed(uint8_t blinks) {
    ledFrames = blinks * 16;
}

void updateLed() {
    if (ledFrames) {
        ledFrames--;
        digitalWrite(PIN_LED, ledFrames & 8 ? HIGH : LOW);
    }
}

bool soundOn() {
    return atm::on();
}

void setSoundOn(bool on) {
    atm::setOn(on);
}

bool musicOn() {
    return musicEnabled;
}

void setMusicOn(bool on) {
    if (on == musicEnabled) {
        return;
    }
    musicEnabled = on;
    if (on) {
        atm::play(SONG);
    } else {
        atm::stop();
    }
}
