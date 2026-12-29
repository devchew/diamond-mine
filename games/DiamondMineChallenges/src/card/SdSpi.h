#pragma once
#include <stdint.h>

// The blocks of the microSD card, over SPI. From CHSd (MIT, see NOTICE), with writing added.
//
// The card shares SPI1 with the panel: call these only between gfx_wait() and the next flush. After any failure
// call init() before the next read or write.
namespace sd {

// Wakes the card up. false: no card (that takes some 15 ms), or not one this can use. Up to a second for a slow card.
bool init();

// One block of 512 bytes, `lba` counted from the start of the card. false: the card did not deliver.
bool read(uint32_t lba, uint8_t *dst);
// The same, read twice: the card's checksums are not looked at, and what goes back to the card must be right.
bool readSure(uint32_t lba, uint8_t *dst);
// Writes a block and reads it back to check it. Can take a few hundred ms when the card tidies itself up.
bool write(uint32_t lba, const uint8_t *src);

} // namespace sd
