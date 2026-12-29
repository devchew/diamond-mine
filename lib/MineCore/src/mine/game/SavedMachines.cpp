#include "SavedMachines.h"
#include "../entities/Entity.h"

static_assert(ENTITY_TYPE_COUNT <= 1 << (CELL_BITS - 2), "a saved machine's type has 3 bits");

// A cell's bits can run on into the next byte.
static void putCell(uint8_t *machines, int cell, uint8_t value) {
    int bit = cell * CELL_BITS;
    uint16_t v = value << (bit % 8);
    machines[bit / 8] |= v;
    if (v > 0xFF) {
        machines[bit / 8 + 1] |= v >> 8;
    }
}

static uint8_t getCell(const uint8_t *machines, int cell) {
    int bit = cell * CELL_BITS;
    uint16_t v = machines[bit / 8];
    if (bit % 8 + CELL_BITS > 8) {
        v |= machines[bit / 8 + 1] << 8;
    }
    return v >> (bit % 8) & ((1 << CELL_BITS) - 1);
}

void packMachines(uint8_t bytes[MACHINE_BYTES]) {
    for (int i = 0; i < CELLS; i++) {
        const Entity *e = getEntityAt(i % MAP_TILES_WIDTH, LOADING_BAY_ROWS + i / MAP_TILES_WIDTH);
        if (e) {
            putCell(bytes, i, e->type << 2 | (e->direction & 3));
        }
    }
}

void unpackMachines(const uint8_t bytes[MACHINE_BYTES]) {
    for (int i = 0; i < CELLS; i++) {
        int x = i % MAP_TILES_WIDTH, y = LOADING_BAY_ROWS + i / MAP_TILES_WIDTH;
        uint8_t m = getCell(bytes, i);
        if (m >> 2 != ENTITY_RAMP && isRowOwned(y)) {
            placeEntity(x, y, m >> 2, m & 3); // nothing for a type there is not
        }
    }
}
