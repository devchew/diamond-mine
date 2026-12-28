#include <Arduino.h>
#include "Sounds.h"
#include "../audio/AtmSynth.h"
#include "../audio/song.h"

// ATM_STEP(Hz, the Hz it sweeps to or 0, ms). The buzzer is at its best between 1 and 4 kHz.
ATM_STEPS(CURSOR) = {ATM_STEP(2100, 0, 8)};
ATM_STEPS(PICK) = {ATM_STEP(1700, 0, 16), ATM_STEP(2600, 0, 26)};
ATM_STEPS(PLACE) = {ATM_STEP(1500, 1000, 18), ATM_STEP(2400, 0, 10)};
ATM_STEPS(ROTATE) = {ATM_STEP(1800, 2400, 24)};
ATM_STEPS(REMOVE) = {ATM_STEP(2200, 1100, 44)};
ATM_STEPS(DENY) = {ATM_STEP(900, 640, 70)};
ATM_STEPS(OPEN) = {ATM_STEP(1560, 0, 24), ATM_STEP(2100, 0, 24), ATM_STEP(2640, 0, 36)};
ATM_STEPS(CLOSE) = {ATM_STEP(2640, 0, 24), ATM_STEP(2100, 0, 24), ATM_STEP(1560, 0, 36)};
ATM_STEPS(BUY) = {ATM_STEP(3140, 0, 24), ATM_REST(10), ATM_STEP(4180, 0, 60)};
ATM_STEPS(MESSAGE) = {ATM_STEP(2100, 0, 40), ATM_REST(20), ATM_STEP(2800, 0, 70)};
ATM_STEPS(LAND) = {ATM_STEP(1560, 0, 60), ATM_STEP(2100, 0, 60), ATM_STEP(2640, 0, 60), ATM_STEP(3140, 0, 140)};
// Noise: a crack, then a rumble dying away.
ATM_STEPS(BLAST) = {ATM_STEP(5000, 3000, 40), ATM_STEP(3000, 800, 160), ATM_STEP(800, 160, 400)};
// C E G, C - G C: a short fanfare.
ATM_STEPS(CONTRACT) = {ATM_STEP(2100, 0, 80), ATM_STEP(2640, 0, 80), ATM_STEP(3140, 0, 80), ATM_STEP(4180, 0, 160),
                         ATM_REST(30), ATM_STEP(3140, 0, 80), ATM_STEP(4180, 0, 300)};
// The long one: up through C, F and G to a high C.
ATM_STEPS(WIN) = {ATM_STEP(2100, 0, 100), ATM_STEP(2640, 0, 100), ATM_STEP(3140, 0, 100), ATM_STEP(4180, 0, 200), ATM_REST(30),
                    ATM_STEP(2100, 0, 100), ATM_STEP(2800, 0, 100), ATM_STEP(3520, 0, 100), ATM_STEP(4180, 0, 200), ATM_REST(30),
                    ATM_STEP(2340, 0, 100), ATM_STEP(3140, 0, 100), ATM_STEP(3960, 0, 100), ATM_STEP(4700, 0, 200), ATM_REST(30),
                    ATM_STEP(3140, 0, 80), ATM_REST(20), ATM_STEP(3140, 0, 80), ATM_REST(20), ATM_STEP(4180, 0, 500)};

// In the order of Sfx, each with its priority.
static const atm::Effect SOUNDS[] = {
    ATM_EFFECT(CURSOR, 0 | atm::SOFT),
    ATM_EFFECT(PICK, 1),
    ATM_EFFECT(PLACE, 1),
    ATM_EFFECT(ROTATE, 1),
    ATM_EFFECT(REMOVE, 1),
    ATM_EFFECT(DENY, 1),
    ATM_EFFECT(OPEN, 1),
    ATM_EFFECT(CLOSE, 1),
    ATM_EFFECT(BUY, 1),
    ATM_EFFECT(MESSAGE, 2),
    ATM_EFFECT(LAND, 3),
    ATM_EFFECT(BLAST, 3 | atm::NOISE),
    ATM_EFFECT(CONTRACT, 4),
    ATM_EFFECT(WIN, 5),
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
