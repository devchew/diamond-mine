#pragma once
#include <stdint.h>
#include "../entities/Entity.h"

// The game around the machines: money, the machines in stock, the shop, the land, contracts and the story.

extern int32_t money;
// Machines in stock, by ENTITY_*: building one takes it, demolishing gives it back.
extern uint8_t stock[ENTITY_TYPE_COUNT];
extern bool shopUnlocked; // the shop opens once the first money is in
extern uint8_t dynamite;  // sticks in stock: each blows up one rock
extern uint8_t beltLevel; // belt upgrades bought: 0 .. BELT_LEVELS - 1
#define BELT_LEVELS 3
// Progress a frame of items on belts (and ramps, splitters) at the current beltLevel: 256 = a cell.
uint8_t beltSpeed();

void initGame(); // after initMap and initEntities: starting stock and the intro

// Something worth saving has changed since the last save (see SaveGame.h).
extern bool gameDirty;

// Alt mode (the menu): machines show their progress and a stuck output. A setting: a new game keeps it.
extern bool altMode;

// The game's progress, as it goes into a save. The machines on the map are saved apart (SaveGame.cpp).
struct GameState {
    int32_t money;
    uint16_t delivered[ITEM_TYPE_COUNT];
    uint16_t contractProgress;
    uint8_t stock[ENTITY_TYPE_COUNT];
    uint8_t contract;
    uint8_t contractsDone;
    uint8_t step;
    uint8_t mapHeight;
    uint8_t flags; // GAME_FLAG_*
    uint8_t dynamite;
    uint8_t beltLevel;
    uint16_t oreDrilled; // bit per ITEM_*: a drill has been built on that ore
    uint16_t oreHinted;  // bit per ITEM_*: what to do with that ore has been told
};
#define GAME_FLAG_SHOP 1
#define GAME_FLAG_WON 2
#define GAME_FLAG_ALT 4  // altMode
#define GAME_FLAG_SWAP 8 // swapAB
#define GAME_FLAG_MUTE 16     // all sound off (so older saves have it on)
#define GAME_FLAG_NO_MUSIC 32 // the tune off
void gameGetState(GameState &s);
// After initMap: puts the progress back (and the land bought), with no messages.
void gameSetState(const GameState &s);
void updateGame(); // once a frame while the game runs: story steps that wait for something

// Called by the ramps for every item that reaches the loading bay: sells it, counts it for the contract.
void gameDeliver(uint8_t itemType);

// Builds from stock at (x, y); a machine it replaces goes back into stock. Says why not in a toast.
bool gameBuild(int x, int y, uint8_t entityType);
// Takes down the machine at (x, y) back into stock. The loading bay's ramps stay.
void gameDemolish(int x, int y);

// Whether the shop sells it / the player may have it.
bool entityUnlocked(uint8_t entityType);
uint16_t entityPrice(uint8_t entityType);
bool gameBuyEntity(uint8_t entityType);

// Dynamite: sold once the late game comes (dynamiteUnlocked), used on rock.
bool dynamiteUnlocked();
uint16_t dynamitePrice();
bool gameBuyDynamite();

// Faster belts: the next level, while there is one.
bool beltUpgradeUnlocked();
bool beltUpgradeForSale();
uint16_t beltUpgradePrice();
bool gameBuyBeltUpgrade();
// Blows up the rock at (x, y) with a stick from stock. Says why not in a toast.
bool gameBlast(int x, int y);

// The next MAP_LAND_STEP rows of the plot.
bool landForSale();
uint16_t landPrice();
bool gameBuyLand();

// The contract being worked on, if any.
bool contractActive();
uint8_t contractItem();
uint16_t contractDelivered();
uint16_t contractAmount();
