#pragma once
#include <stdint.h>
#include "../entities/Entity.h"
#include "Challenges.h"

// The game around the machines. A challenge is played in turns of: design the mine with everything switched
// off, run it with nothing to be changed until the goal is delivered, then see what it cost and how long it took.

enum class Phase : uint8_t {
    Design,
    Run,
    Done, // the summary is open
};
extern Phase phase;

#define CHALLENGE_NONE 0xFF
extern uint8_t currentChallenge; // index into CHALLENGES; CHALLENGE_NONE until one is opened
const Challenge &challenge();    // the current one: only when there is one

// The best results so far, each on its own: they may come from two different mines.
struct Record {
    uint16_t cost; // $
    uint16_t time; // tenths of a second; 0 = never done
};
extern Record records[MAX_CHALLENGES];
#define STAR_DONE 1
#define STAR_COST 2
#define STAR_TIME 4
uint8_t starsFor(const Challenge &c, const Record &r); // STAR_* bits

// Something worth saving has changed since the last save (see SaveGame.h).
extern bool gameDirty;

// Alt mode (the menu): machines show their progress and a stuck output.
extern bool altMode;

// Progress a frame of items on belts (and ramps, splitters): 256 = a cell, so 64 frames a cell.
constexpr uint8_t beltSpeed() {
    return 4;
}

// An empty plot of CHALLENGES[index], ready for the design.
void gameOpen(uint8_t index);
// Takes every machine down; stops the run first.
void gameClear();

// Switches the machines on. Says why not in a toast.
void gameStart();
// Back to the design, with the machines as they were and nothing on the belts.
void gameStop();
// Once a frame: runs the machines, `steps` times over. The result does not depend on it.
void updateGame(uint8_t steps);

// Called by the ramps for every item that reaches the loading bay.
void gameDeliver(uint8_t itemType);
uint16_t gameDelivered(); // of the goal, in this run
uint16_t gameTime();      // of this run, tenths of a second

// What the machines on the plot cost, together or of one type.
uint16_t gameCost();
uint8_t entityCount(uint8_t entityType);
uint16_t entityPrice(uint8_t entityType);

// The run just finished (Phase::Done), and which records it set: STAR_COST, STAR_TIME.
const Record &gameResult();
uint8_t gameNewRecords();

// Builds at (x, y), in place of what is there. Only in the design. Says why not in a toast.
bool gameBuild(int x, int y, uint8_t entityType);
// Takes down the machine at (x, y). The loading bay's ramps stay.
void gameDemolish(int x, int y);

// "1:02.3"; returns the end, as CHGame's fmt functions.
char *fmtTenths(char *p, uint16_t tenths);
