// See SdSpi.h. From CHSd's SdSpi.cpp (MIT, see NOTICE): stream() is gone, write() is new.
#pragma GCC optimize("Os", "no-ipa-sra", "no-jump-tables", "no-guess-branch-probability")
#include "SdSpi.h"
#include <Arduino.h>

namespace sd {

// SPI1: master, software NSS held high, mode 0, 8-bit, MSB first.
static const uint32_t SPI_MASTER = (1u << 2) | (1u << 8) | (1u << 9);   // MSTR | SSI | SSM
static const uint32_t SPE = 1u << 6, RXNE = 1u << 0, BSY = 1u << 7;
static const uint8_t BR_IDENT = 7;              // 48 MHz / 256 = 187.5 kHz
static const uint8_t BR_RUN = 1;                // 12 MHz: polled bytes are slower than the wire anyway
// A block never read since power-up can take some cards 300-770 ms to
// deliver (measured by HypeRunner on a 16 GB card), hence the long token
// wait. The busy wait shares it: a card may take 250 ms or more over a write,
// and an empty slot reads 0xFF (not busy) at once.
static const uint32_t WAIT_US = 1000000, INIT_US = 1000000;

// The card's chip select: PB11 on CHGame Rev0, PB3 on Rev1 (where PB11 is
// the A button). The panel's, PA4, is the same on both.
#if defined(ARDUINO_CHGAME_REV1)
#define SD_CS_PORT GPIOB
#define SD_CS_BIT  (1u << 3)
#else
#define SD_CS_PORT GPIOB
#define SD_CS_BIT  (1u << 11)
#endif

static uint8_t br;
static bool hc;                                 // block addressing (SDHC/SDXC)
static uint16_t lcdCtlr1;                       // CHGfx's SPI1 setup, put back afterwards

static uint8_t xfer(uint8_t b) {
    SPI1->DATAR = b;
    while (!(SPI1->STATR & RXNE)) {}
    return (uint8_t)SPI1->DATAR;
}

// BR and the frame size may change only while SPE is clear.
static void spiSet(uint32_t ctlr1) {
    while (SPI1->STATR & BSY) {}
    SPI1->CTLR1 = (uint16_t)(ctlr1 & ~SPE);
    SPI1->CTLR1 = (uint16_t)ctlr1;
}

static void claim() {
    GPIOA->BSHR = 1u << 4;                      // the panel deselected
    lcdCtlr1 = (uint16_t)SPI1->CTLR1;
    spiSet(SPI_MASTER | SPE | ((uint32_t)br << 3));
    (void)SPI1->DATAR;                          // the panel never reads: RXNE and OVR are set
    (void)SPI1->STATR;
    SD_CS_PORT->BCR = SD_CS_BIT;                // card selected
}

// The card drives DO until it sees a clock with CS high.
static void release() {
    SD_CS_PORT->BSHR = SD_CS_BIT;
    xfer(0xFF);
    spiSet(lcdCtlr1);
}

// Clocks 0xFF until a start token arrives (tok: anything but 0xFF) or busy
// ends (!tok: 0xFF), or WAIT_US runs out. Returns the last byte.
static uint8_t wait(bool tok) {
    uint32_t t0 = micros();
    uint8_t b;
    do b = xfer(0xFF); while ((b == 0xFF) == tok && micros() - t0 <= WAIT_US);
    return b;
}

// 48-bit command frame: 01 + index, the argument MSB first, CRC7 and the end
// bit. Only CMD0 and CMD8 are checked by a card in SPI mode (CRC is left
// off): their CRCs are the two constants. R1 arrives within 8 bytes; bit 7
// set means nothing answered.
//
// One idle byte goes first: the SD spec's N_RC, at least 8 clocks between a
// response and the next command (Physical Layer Simplified Specification,
// SPI mode timing, 7.5). Many cards do without it; a strict one (a SanDisk
// 32 GB, "SK32G") is still finishing its last response, takes the command
// misaligned (CMD0 answered 01, then C1 7F, then every answer 6 bits off)
// and stops answering until it loses power. The bootloader's sd.c does the
// same. It costs one byte per command, not per block.
static uint8_t cmd(uint8_t c, uint32_t arg) {
    xfer(0xFF);
    xfer((uint8_t)(0x40 | c));
    for (int sh = 24; sh >= 0; sh -= 8) xfer((uint8_t)(arg >> sh));
    xfer(c == 8 ? 0x87 : 0x95);
    uint8_t r;
    uint32_t k = 9;
    do r = xfer(0xFF); while ((r & 0x80) && --k);
    return r;
}

static uint32_t rd32() {
    uint32_t r = 0;
    for (uint32_t i = 4; i; i--) r = (r << 8) | xfer(0xFF);
    return r;
}

// Identification at 187.5 kHz with CS low (spec figure 7-2).
static bool ident() {
    uint8_t r;
    uint32_t k = 20;
    wait(false);
    while (cmd(0, 0) != 0x01)                   // GO_IDLE_STATE: enter SPI mode
        if (!--k) return false;
    // CRC_ON_OFF off, the card's default, which the fixed CRC bytes rely on.
    // CHSDtoUSB turns checking on, the card stays powered across a reset (an
    // upload from CHSDtoUSB starts the game straight away), and CMD0 may not
    // turn it off again (the bootloader's sd.c does the same). Bit 0 is the
    // option; bits 31:1 are stuff bits, chosen so that the frame's CRC is
    // 0x95 like the rest: 12 B against 24 B for a third constant. A card that
    // minded them would leave CRC as it was, which is no worse than before.
    cmd(59, 0x9A);
    bool v2 = false;
    r = cmd(8, 0x1AA);                          // SEND_IF_COND 2.7-3.6 V, check pattern 0xAA
    if (!(r & 0x04)) {                          // not an illegal command: v2.00 or later
        if (r != 0x01 || (rd32() & 0xFFF) != 0x1AA) return false;
        v2 = true;
    }
    uint32_t t0 = micros();
    do {                                        // ACMD41 (HCS on v2) until idle clears
        r = cmd(55, 0);
        if (r <= 1) r = cmd(41, v2 ? 1ul << 30 : 0);
        if (r > 1 || micros() - t0 > INIT_US) return false;
    } while (r);
    hc = false;
    if (v2) {                                   // READ_OCR: CCS = block addressing
        if (cmd(58, 0)) return false;
        hc = (rd32() >> 30) & 1;
    }
    return hc || cmd(16, 512) == 0;             // SDSC: 512-byte blocks
}

bool init() {
    GPIOA->BSHR = 1u << 6;                      // MISO pulled up: an empty slot reads 0xFF
    GPIOA->CFGLR = (GPIOA->CFGLR & ~(0xFul << 24)) | (0x8ul << 24);
    br = BR_IDENT;
    claim();
    SD_CS_PORT->BSHR = SD_CS_BIT;
    for (uint32_t k = 10; k; k--) xfer(0xFF);   // >= 74 clocks with CS high
    SD_CS_PORT->BCR = SD_CS_BIT;
    bool ok = ident();
    release();
    br = BR_RUN;
    return ok;
}

// Reads a block into dst; or, if that is nullptr, compares it with `expected`.
static bool get(uint32_t lba, uint8_t *dst, const uint8_t *expected) {
    claim();
    bool ok = wait(false) == 0xFF && cmd(17, hc ? lba : lba << 9) == 0 && wait(true) == 0xFE;
    if (ok) {
        for (uint32_t i = 0; i < 512; i++) {
            uint8_t b = xfer(0xFF);
            if (dst) dst[i] = b;
            else if (b != expected[i]) ok = false;  // the rest must still be clocked out
        }
        xfer(0xFF);                             // the CRC16, unused
        xfer(0xFF);
    }
    release();
    return ok;
}

// CMD24: the block goes after a start token; the card answers xxx00101 if it took it, then holds the line low
// while it writes. CMD13 tells whether that went well.
static bool put(uint32_t lba, const uint8_t *src) {
    claim();
    bool ok = wait(false) == 0xFF && cmd(24, hc ? lba : lba << 9) == 0;
    if (ok) {
        xfer(0xFF);
        xfer(0xFE);
        for (uint32_t i = 0; i < 512; i++) xfer(src[i]);
        xfer(0xFF);                             // the CRC16, not checked by the card
        xfer(0xFF);
        uint8_t r;
        uint32_t k = 9;
        do r = xfer(0xFF); while (r == 0xFF && --k);
        ok = (r & 0x1F) == 0x05 && wait(false) == 0xFF && cmd(13, 0) == 0 && xfer(0xFF) == 0;
    }
    release();
    return ok;
}

bool read(uint32_t lba, uint8_t *dst) {
    return get(lba, dst, nullptr);
}

bool readSure(uint32_t lba, uint8_t *dst) {
    return get(lba, dst, nullptr) && get(lba, nullptr, dst);
}

bool write(uint32_t lba, const uint8_t *src) {
    for (uint32_t tries = 2; tries; tries--) {
        if (!put(lba, src)) return false;
        if (get(lba, nullptr, src)) return true;
    }
    return false;
}

}  // namespace sd
