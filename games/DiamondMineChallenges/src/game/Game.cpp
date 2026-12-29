#include "Game.h"
#include "MineCard.h"
#include "SaveGame.h"
#include <mine/game/Sounds.h>
#include <mine/map/Map.h>
#include <mine/ui/Dialog.h>

Phase phase = Phase::Design;
bool watching = false;
uint8_t currentChallenge = CHALLENGE_NONE;
Record records[MAX_CHALLENGES];

static uint32_t ticks = 0; // frames of the game this run has taken
static uint16_t delivered = 0;
static Record result;
static uint8_t newRecords = 0;

#define TICKS_PER_TENTH 6

// Something the player asked for cannot be done: says why.
static void refuse(const char *why) {
    dialogToast(why);
    sfx(Sfx::Deny);
}

uint8_t beltSpeed() {
    return 4; // always: 64 frames a cell
}

const Challenge &challenge() {
    return CHALLENGES[currentChallenge];
}

uint8_t starsFor(const Challenge &c, const Record &r) {
    if (r.time == 0) {
        return 0;
    }
    return STAR_DONE | (r.cost <= c.starCost ? STAR_COST : 0) | (r.time <= c.starTime * 10 ? STAR_TIME : 0);
}

void gameOpen(uint8_t index) {
    currentChallenge = index;
    phase = Phase::Design;
    machinesOn = false;
    delivered = 0;
    ticks = 0;
    initMap(challenge().plot, challenge().rows);
    initEntities();
}

void gameClear() {
    gameStop();
    initEntities();
    gameDirty = true;
}

void gameStart() {
    if (phase != Phase::Design) {
        return;
    }
    if (entityCount(ENTITY_DRILL) == 0) {
        refuse("Put a drill on ore first");
        return;
    }
    requestSave(); // the design, in case the console is switched off
    delivered = 0;
    ticks = 0;
    resetEntities(); // every run of the same mine starts, and so ends, the same
    machinesOn = true;
    phase = Phase::Run;
    sfx(Sfx::Open);
}

void gameStop() {
    if (phase == Phase::Design) {
        return;
    }
    machinesOn = false;
    resetEntities();
    delivered = 0;
    ticks = 0;
    phase = Phase::Design;
}

static void finish() {
    machinesOn = false;
    phase = Phase::Done;
    result.cost = gameCost();
    result.time = gameTime();
    newRecords = 0;
    if (watching) {
        sfx(Sfx::Contract);
        return;
    }
    Record &best = records[currentChallenge];
    if (best.time == 0 || result.cost < best.cost) {
        best.cost = result.cost;
        newRecords |= STAR_COST;
    }
    if (best.time == 0 || result.time < best.time) {
        best.time = result.time;
        newRecords |= STAR_TIME;
    }
    bool allStars = starsFor(challenge(), result) == (STAR_DONE | STAR_COST | STAR_TIME);
    sfx(allStars ? Sfx::Win : Sfx::Contract);
    blinkLed(allStars ? 15 : 3);
    saveGameNow();
    cardSaveMine();
}

void updateGame(uint8_t steps) {
    for (; steps && phase == Phase::Run; steps--) {
        ticks++;
        updateEntities();
        if (delivered >= challenge().amount) {
            finish();
        }
    }
}

void gameDeliver(uint8_t itemType) {
    if (phase == Phase::Run && itemType == challenge().item && delivered < UINT16_MAX) {
        delivered++;
    }
}

uint16_t gameDelivered() {
    return delivered;
}

uint16_t gameTime() {
    uint32_t tenths = (ticks + TICKS_PER_TENTH - 1) / TICKS_PER_TENTH;
    return tenths < UINT16_MAX ? tenths : UINT16_MAX;
}

uint8_t entityCount(uint8_t entityType) {
    uint8_t n = 0;
    for (const Entity &e : entities) {
        n += e.type == entityType;
    }
    return n;
}

uint16_t gameCost() {
    uint16_t sum = 0;
    for (const Entity &e : entities) {
        sum += entityPrice(e.type);
    }
    return sum;
}

uint16_t entityPrice(uint8_t entityType) {
    switch (entityType) {
    case ENTITY_CONVEYOR:
        return 3;
    case ENTITY_DRILL:
        return 25;
    case ENTITY_SMELTER:
        return 60;
    case ENTITY_CRUSHER:
        return 80;
    case ENTITY_SPLITTER:
        return 20;
    default:
        return 0; // the ramps come with the bay
    }
}

const Record &gameResult() {
    return result;
}

uint8_t gameNewRecords() {
    return newRecords;
}

// Only in the design; the cost follows from what stands on the plot.
bool gameBuild(int x, int y, uint8_t entityType) {
    if (phase != Phase::Design || !isRowOwned(y) || entityType == ENTITY_NONE) {
        return false;
    }
    const Entity *old = getEntityAt(x, y);
    if (old && old->type == entityType) {
        return false; // already there
    }
    uint8_t tile = getTileAt(x, y);
    if (!canPlaceEntity(tile, entityType)) {
        if (tile == MAP_STONE) {
            refuse("Rock: nothing goes here");
        } else if (entityType == ENTITY_DRILL && tile != MAP_BAY && tile != MAP_BAY_DOCK) {
            refuse("A drill needs ore under it");
        }
        return false;
    }
    if (!placeEntity(x, y, entityType)) {
        return false;
    }
    sfx(Sfx::Place);
    gameDirty = true;
    return true;
}

void gameDemolish(int x, int y) {
    const Entity *e = getEntityAt(x, y);
    if (phase != Phase::Design || !e || e->type == ENTITY_RAMP) {
        return;
    }
    removeEntity(x, y);
    sfx(Sfx::Remove);
    gameDirty = true;
}

char *fmtTenths(char *p, uint16_t tenths) {
    p = fmtTime(p, tenths / 10);
    *p++ = '.';
    return fmtInt(p, tenths % 10);
}
