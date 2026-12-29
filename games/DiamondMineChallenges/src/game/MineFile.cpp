#include "MineFile.h"
#include <mine/entities/Entity.h>
#include <mine/map/Map.h>

static const char MACHINES[ENTITY_TYPE_COUNT + 1] = ".bDS?CY"; // by ENTITY_*; the ramps are not in the file
static const char DIRECTIONS[] = "^>v<";                       // 0 up .. 3 left
static_assert(8 + 3 + 14 + 1 + 11 + 11 + (MAP_MAX_HEIGHT - LOADING_BAY_ROWS) * (MAP_TILES_WIDTH * 2 + 1) <= MINE_FILE_MAX,
              "the largest mine must fit");

uint16_t mineToText(char text[MINE_FILE_MAX], const Record &r) {
    char *p = fmtStr(text, "DMINE 1\n");
    *p++ = '0' + (currentChallenge + 1) / 10;
    *p++ = '0' + (currentChallenge + 1) % 10;
    *p++ = ' ';
    p = fmtStr(p, challenge().name);
    p = fmtStr(p, "\ncost ");
    p = fmtInt(p, r.cost);
    p = fmtStr(p, "\ntime ");
    p = fmtInt(p, r.time);
    *p++ = '\n';
    for (uint8_t y = LOADING_BAY_ROWS; y < currentMapHeight; y++) {
        for (uint8_t x = 0; x < MAP_TILES_WIDTH; x++) {
            const Entity *e = getEntityAt(x, y);
            *p++ = MACHINES[e ? e->type : ENTITY_NONE];
            *p++ = e ? DIRECTIONS[e->direction & 3] : ' ';
        }
        *p++ = '\n';
    }
    return p - text;
}

// Reads the text from start to end; past the end there are only 0s.
struct Reader {
    const char *p, *end;

    char peek() const {
        return p < end ? *p : 0;
    }
    bool skip(const char *what) {
        for (; *what; what++, p++) {
            if (peek() != *what) {
                return false;
            }
        }
        return true;
    }
    // 1..65535; 0 if there is no such number.
    uint16_t number() {
        uint32_t n = 0;
        while (peek() >= '0' && peek() <= '9') {
            n = n * 10 + (*p++ - '0');
            if (n > UINT16_MAX) {
                return 0;
            }
        }
        return n;
    }
    // Over the end of the line, and what is left of it: only blanks if `blank`.
    bool line(bool blank) {
        while (peek() && peek() != '\n') {
            if (blank && *p != ' ' && *p != '\r') {
                return false;
            }
            p++;
        }
        p++;
        return true;
    }
};

// Where c is in `list`, -1 if it is not.
static int indexIn(const char *list, char c) {
    for (int i = 0; list[i]; i++) {
        if (list[i] == c) {
            return i;
        }
    }
    return -1;
}

bool mineFromText(const char *text, uint32_t size, uint8_t index, Record &r, bool build) {
    if (size > MINE_FILE_MAX) {
        return false;
    }
    Reader in = {text, text + size};
    if (!in.skip("DMINE 1") || !in.line(true) || in.number() != index + 1 || !in.line(false)) {
        return false;
    }
    if (!in.skip("cost ") || !in.line(false) || !in.skip("time ")) {
        return false;
    }
    r.time = in.number();
    if (r.time == 0 || !in.line(true)) {
        return false;
    }
    r.cost = 0;
    for (uint8_t y = 0; y < CHALLENGES[index].rows; y++) {
        for (uint8_t x = 0; x < MAP_TILES_WIDTH; x++) {
            char c = in.peek();
            if (!c || c == '\n' || c == '\r') {
                return false;
            }
            int type = indexIn(MACHINES, c);
            in.p++;
            if (type < 0 || type == ENTITY_RAMP) {
                return false;
            }
            if (type == ENTITY_NONE) {
                if (in.peek() == ' ') { // an editor may have cut it off at the end of the line
                    in.p++;
                }
                continue;
            }
            int direction = indexIn(DIRECTIONS, in.peek());
            in.p++;
            if (direction < 0) {
                return false;
            }
            r.cost += entityPrice(type);
            if (build && !placeEntity(x, LOADING_BAY_ROWS + y, type, direction)) {
                return false;
            }
        }
        if (!in.line(true)) {
            return false;
        }
    }
    return true;
}

uint32_t mineHash() {
    uint32_t h = 2166136261u ^ currentChallenge; // FNV-1a
    for (uint8_t y = LOADING_BAY_ROWS; y < currentMapHeight; y++) {
        for (uint8_t x = 0; x < MAP_TILES_WIDTH; x++) {
            const Entity *e = getEntityAt(x, y);
            h = (h ^ (e ? e->type << 2 | (e->direction & 3) : 0)) * 16777619u;
        }
    }
    return h ? h : 1;
}
