#include "Game.h"
#include <mine/game/Sounds.h>
#include "../map/Plot.h"
#include <mine/ui/Dialog.h>

int32_t money = 0;
uint8_t stock[ENTITY_TYPE_COUNT];
bool shopUnlocked = false;
uint8_t dynamite = 0;
uint8_t beltLevel = 0;

#define START_CONVEYORS 12
#define START_DRILLS 1
#define SHOP_OPEN_MONEY 25  // the shop opens when this much is in the bank
#define CONTRACT_OFFER_AT 5 // coal sold before the first contract is offered
#define DYNAMITE_AFTER 3    // contracts done before the shop sells dynamite (the late game: silver, diamonds)
#define DYNAMITE_PRICE 150
#define BELT_UPGRADE_AFTER 2 // contracts done before the shop sells faster belts

static const uint8_t BELT_SPEEDS[BELT_LEVELS] = {4, 6, 8};          // 64, ~43, 32 frames a cell
static const uint16_t BELT_UPGRADE_PRICES[BELT_LEVELS - 1] = {800, 2500}; // to level 1, to level 2

// ---- Contracts: one after another; finishing one pays its bonus and offers the next. ----

struct Contract {
    uint8_t item;
    uint16_t amount;
    uint16_t bonus;
    const char *offerTitle;
    const char *offer;
    const char *doneTitle;
    const char *done;
};

static const Contract CONTRACTS[] = {
    {ITEM_COAL, 100, 150,
     "Contract", "A power plant needs\n100 coal. Deliver\nit and get a $150\nbonus.",
     "Contract done", "Bonus: $150!\nThe smelter is in\nthe shop now: it\nmakes bars, worth\nmuch more than ore."},
    {ITEM_IRON_BAR, 20, 300,
     "Contract", "A factory wants 20\niron bars, for\n$300. Put a drill\non iron ore.",
     "Contract done", "Bonus: $300!"},
    {ITEM_COPPER_BAR, 20, 500,
     "Contract", "Wire makers need 20\ncopper bars, for\n$500. No copper ore\nyet? It is on the\nland for sale.",
     "Contract done", "Bonus: $500!"},
    {ITEM_SILVER_BAR, 10, 800,
     "Contract", "A jeweller wants 10\nsilver bars, for\n$800. Silver ore\nlies further on\nyour plot.",
     "Contract done", "Bonus: $800!\nNo more contracts.\nThey say the\ndiamonds are at the\nvery end of your\nplot: go and get\nthem!"},
};
#define CONTRACT_COUNT (sizeof(CONTRACTS) / sizeof(CONTRACTS[0]))
#define CONTRACT_NONE 0xFF

static uint8_t contract = CONTRACT_NONE; // index into CONTRACTS, CONTRACT_NONE before the first and after the last
static uint8_t contractsDone = 0;
static uint16_t contractProgress = 0;

// ---- Story: the steps that wait for something to happen. ----

enum StoryStep : uint8_t {
    STEP_FIRST_SALE,     // waiting for the first item sold
    STEP_CONTRACT_OFFER, // waiting for a little coal before offering the first contract
    STEP_FREE_PLAY,      // contracts and land from here on
};
static StoryStep step = STEP_FIRST_SALE;
static uint16_t delivered[ITEM_TYPE_COUNT]; // items sold, all time
static bool oreSeen[ITEM_TYPE_COUNT];       // ore of each kind on land the player owns
static bool won = false;                    // a diamond has been sold: the goal of the game
static uint16_t oreDrilled = 0;             // bit per ITEM_*: a drill was built on that ore
static uint16_t oreHinted = 0;              // bit per ITEM_*: the hint on that ore has been shown

#define ORE_BIT(item) ((uint16_t)(1u << (item)))

// Something the player asked for cannot be done: says why.
static void refuse(const char *why) {
    dialogToast(why);
    sfx(Sfx::Deny);
}

// ---- Hints: what to do with an ore, told when the first drill goes on it (and its machine is in the shop). ----

struct OreHint {
    uint8_t ore;
    const char *title;
    const char *text;
};

static const OreHint ORE_HINTS[] = {
    {ITEM_IRON_ORE, "Iron ore", "Iron ore sells for\nlittle. Feed it\ninto the back of a\nsmelter: iron bars\npay four times as\nmuch."},
    {ITEM_COPPER_ORE, "Copper ore", "Copper ore: smelt\nit into copper\nbars, worth four\ntimes as much."},
    {ITEM_SILVER_ORE, "Silver ore", "Silver ore must\nfirst go through a\ncrusher, then a\nsmelter. The\ncrusher is in the\nshop now."},
};
#define ORE_HINT_COUNT (sizeof(ORE_HINTS) / sizeof(ORE_HINTS[0]))

static void updateHints() {
    if (!entityUnlocked(ENTITY_SMELTER)) {
        return; // every hint needs a smelter: they wait for it
    }
    for (uint8_t i = 0; i < ORE_HINT_COUNT; i++) {
        uint16_t bit = ORE_BIT(ORE_HINTS[i].ore);
        if ((oreDrilled & bit) && !(oreHinted & bit)) {
            oreHinted |= bit;
            gameDirty = true;
            dialogPush(ORE_HINTS[i].title, ORE_HINTS[i].text);
        }
    }
}

static void startContract(uint8_t index) {
    contract = index;
    contractProgress = 0;
    dialogPush(CONTRACTS[index].offerTitle, CONTRACTS[index].offer);
}

// The kinds of ore on the land owned so far; a new one gets a message.
static void discoverOre(bool announce) {
    for (int y = 0; y < currentMapHeight; y++) {
        for (int x = 0; x < MAP_TILES_WIDTH; x++) {
            uint8_t ore = mapTileOre(getTileAt(x, y));
            if (ore == ITEM_NONE || oreSeen[ore]) {
                continue;
            }
            oreSeen[ore] = true;
            if (!announce) {
                continue;
            }
            // What to do with it is told once a drill is on it (updateHints).
            if (ore == ITEM_COPPER_ORE) {
                dialogPush("New ore", "Copper ore on the\nnew land!");
            } else if (ore == ITEM_SILVER_ORE) {
                dialogPush("New ore", "Silver ore on the\nnew land!");
            } else if (ore == ITEM_DIAMOND) {
                dialogPush("Diamonds!", "You found them at\nlast! Put a drill\non them and deliver\none to the bay.");
            } else {
                dialogPush("New ore", itemName(ore));
            }
        }
    }
}

void initGame() {
    money = 0;
    for (int i = 0; i < ENTITY_TYPE_COUNT; i++) {
        stock[i] = 0;
    }
    stock[ENTITY_CONVEYOR] = START_CONVEYORS;
    stock[ENTITY_DRILL] = START_DRILLS;
    shopUnlocked = false;
    dynamite = 0;
    beltLevel = 0;
    oreDrilled = 0;
    oreHinted = 0;
    contract = CONTRACT_NONE;
    contractsDone = 0;
    contractProgress = 0;
    step = STEP_FIRST_SALE;
    for (int i = 0; i < ITEM_TYPE_COUNT; i++) {
        delivered[i] = 0;
        oreSeen[i] = false;
    }
    won = false;
    discoverOre(false);

    dialogPush("Diamond Mine", "You are an engineer\nand you have just\nbought a plot of\nland: narrow, but\nvery, very long.");
    dialogPush("Diamond Mine", "You can only afford\nthe first few\nmetres of it. But\nsomewhere at its\nfar end lie\ndiamonds.");
    dialogPush("First steps", "Put the drill on\ncoal, facing a ramp\n(orange) of the\nloading bay. Belts\ncarry what it\nmines. The bay\nsells it all.");
    dialogPush("Controls", swapAB ? "D-pad: move\nA: build\nHold A + D-pad:\n  a line of belts\nB: rotate\nSELECT: machine\nHold START: menu"
                                   : "D-pad: move\nB: build\nHold B + D-pad:\n  a line of belts\nA: rotate\nSELECT: machine\nHold START: menu");
}

void gameGetState(GameState &s) {
    s.money = money;
    for (int i = 0; i < ITEM_TYPE_COUNT; i++) {
        s.delivered[i] = delivered[i];
    }
    s.contractProgress = contractProgress;
    for (int i = 0; i < ENTITY_TYPE_COUNT; i++) {
        s.stock[i] = stock[i];
    }
    s.contract = contract;
    s.contractsDone = contractsDone;
    s.step = step;
    s.mapHeight = currentMapHeight;
    s.flags = (shopUnlocked ? GAME_FLAG_SHOP : 0) | (won ? GAME_FLAG_WON : 0) | (altMode ? GAME_FLAG_ALT : 0) | (swapAB ? GAME_FLAG_SWAP : 0) | (soundOn() ? 0 : GAME_FLAG_MUTE) | (musicOn() ? 0 : GAME_FLAG_NO_MUSIC);
    s.dynamite = dynamite;
    s.beltLevel = beltLevel;
    s.oreDrilled = oreDrilled;
    s.oreHinted = oreHinted;
}

void gameSetState(const GameState &s) {
    money = s.money;
    for (int i = 0; i < ITEM_TYPE_COUNT; i++) {
        delivered[i] = s.delivered[i];
        oreSeen[i] = false;
    }
    contractProgress = s.contractProgress;
    for (int i = 0; i < ENTITY_TYPE_COUNT; i++) {
        stock[i] = s.stock[i];
    }
    contract = s.contract < CONTRACT_COUNT ? s.contract : CONTRACT_NONE;
    contractsDone = s.contractsDone;
    step = s.step <= STEP_FREE_PLAY ? (StoryStep)s.step : STEP_FREE_PLAY;
    currentMapHeight = s.mapHeight >= MAP_START_HEIGHT && s.mapHeight <= MAP_MAX_HEIGHT ? s.mapHeight : MAP_START_HEIGHT;
    shopUnlocked = s.flags & GAME_FLAG_SHOP;
    won = s.flags & GAME_FLAG_WON;
    altMode = s.flags & GAME_FLAG_ALT;
    swapAB = s.flags & GAME_FLAG_SWAP;
    setSoundOn(!(s.flags & GAME_FLAG_MUTE));
    setMusicOn(!(s.flags & GAME_FLAG_NO_MUSIC));
    dynamite = s.dynamite;
    beltLevel = s.beltLevel < BELT_LEVELS ? s.beltLevel : BELT_LEVELS - 1;
    oreDrilled = s.oreDrilled;
    oreHinted = s.oreHinted;
    discoverOre(false); // ore on the land already bought is no news
    gameDirty = false;
}

void updateGame() {
    if (step == STEP_FIRST_SALE) {
        for (int i = 1; i < ITEM_TYPE_COUNT; i++) {
            if (delivered[i]) {
                dialogPush("Sold!", "Your first load is\nsold. Keep it\ncoming: every item\npays.");
                step = STEP_CONTRACT_OFFER;
                break;
            }
        }
    } else if (step == STEP_CONTRACT_OFFER && delivered[ITEM_COAL] >= CONTRACT_OFFER_AT) {
        startContract(0);
        step = STEP_FREE_PLAY;
    }

    if (!shopUnlocked && money >= SHOP_OPEN_MONEY) {
        shopUnlocked = true;
        dialogPush("Shop open", "Money in the bank!\nPress START to buy\nbelts, drills and\nmore land.");
    }

    updateHints();

    if (!won && delivered[ITEM_DIAMOND]) {
        won = true;
        sfx(Sfx::Win);
        blinkLed(15);
        dialogPush("You are rich!", "Your first diamond\nis sold: the mine\nis made. Thanks for\nplaying! Keep\nmining if you like.");
    }

    if (contract != CONTRACT_NONE && contractProgress >= CONTRACTS[contract].amount) {
        const Contract &c = CONTRACTS[contract];
        money += c.bonus;
        sfx(Sfx::Contract);
        blinkLed(3);
        dialogPush(c.doneTitle, c.done);
        contractsDone++;
        if (contractsDone == DYNAMITE_AFTER) {
            dialogPush("Dynamite", swapAB ? "The shop sells\ndynamite now. Pick\nit with SELECT and\npress A on a rock\nto blow it up and\nfree the land under\nit."
                                   : "The shop sells\ndynamite now. Pick\nit with SELECT and\npress B on a rock\nto blow it up and\nfree the land under\nit.");
        }
        if (contract + 1u < CONTRACT_COUNT) {
            startContract(contract + 1);
        } else {
            contract = CONTRACT_NONE;
        }
    }
}

// Sells it, and counts it for the contract.
void gameDeliver(uint8_t itemType) {
    if (itemType == ITEM_NONE || itemType >= ITEM_TYPE_COUNT) {
        return;
    }
    money += itemPrice(itemType);
    gameDirty = true;
    if (delivered[itemType] < UINT16_MAX) {
        delivered[itemType]++;
    }
    if (contract != CONTRACT_NONE && CONTRACTS[contract].item == itemType) {
        contractProgress++;
    }
}

// Builds from stock; a machine it replaces goes back into stock.
bool gameBuild(int x, int y, uint8_t entityType) {
    if (!isRowOwned(y) || entityType == ENTITY_NONE) {
        return false;
    }
    Entity *old = getEntityAt(x, y);
    if (old && old->type == entityType) {
        return false; // already there
    }
    if (stock[entityType] == 0) {
        refuse(shopUnlocked ? "None left: buy in the shop" : "None left");
        return false;
    }
    uint8_t tile = getTileAt(x, y);
    if (!canPlaceEntity(tile, entityType)) {
        if (tile == MAP_STONE) {
            refuse(dynamiteUnlocked() ? "Rock: blow it up first" : "Rock: nothing goes here");
        } else if (entityType == ENTITY_DRILL && tile != MAP_BAY && tile != MAP_BAY_DOCK) {
            refuse("A drill needs ore under it");
        }
        return false;
    }
    uint8_t oldType = old ? old->type : ENTITY_NONE;
    if (!placeEntity(x, y, entityType)) {
        return false;
    }
    stock[entityType]--;
    sfx(Sfx::Place);
    gameDirty = true;
    if (entityType == ENTITY_DRILL) {
        oreDrilled |= ORE_BIT(mapTileOre(tile));
    }
    if (oldType != ENTITY_NONE && stock[oldType] < UINT8_MAX) {
        stock[oldType]++;
    }
    return true;
}

// Back into stock.
void gameDemolish(int x, int y) {
    Entity *e = getEntityAt(x, y);
    if (!e || e->type == ENTITY_RAMP) {
        return;
    }
    if (stock[e->type] < UINT8_MAX) {
        stock[e->type]++;
    }
    removeEntity(x, y);
    sfx(Sfx::Remove);
    gameDirty = true;
}

bool entityUnlocked(uint8_t entityType) {
    switch (entityType) {
    case ENTITY_CONVEYOR:
    case ENTITY_DRILL:
        return true;
    case ENTITY_SMELTER:
    case ENTITY_SPLITTER:
        return contractsDone >= 1;
    case ENTITY_CRUSHER:
        return oreHinted & ORE_BIT(ITEM_SILVER_ORE); // with the hint on the first drill on silver
    default:
        return false;
    }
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
        return 0;
    }
}

bool gameBuyEntity(uint8_t entityType) {
    uint16_t price = entityPrice(entityType);
    if (!entityUnlocked(entityType) || money < price || stock[entityType] == UINT8_MAX) {
        return false;
    }
    money -= price;
    stock[entityType]++;
    gameDirty = true;
    return true;
}

bool dynamiteUnlocked() {
    return contractsDone >= DYNAMITE_AFTER;
}

uint16_t dynamitePrice() {
    return DYNAMITE_PRICE;
}

bool gameBuyDynamite() {
    if (!dynamiteUnlocked() || money < DYNAMITE_PRICE || dynamite == UINT8_MAX) {
        return false;
    }
    money -= DYNAMITE_PRICE;
    dynamite++;
    gameDirty = true;
    return true;
}

uint8_t beltSpeed() {
    return BELT_SPEEDS[beltLevel < BELT_LEVELS ? beltLevel : BELT_LEVELS - 1];
}

bool beltUpgradeUnlocked() {
    return contractsDone >= BELT_UPGRADE_AFTER;
}

bool beltUpgradeForSale() {
    return beltLevel + 1 < BELT_LEVELS;
}

uint16_t beltUpgradePrice() {
    return BELT_UPGRADE_PRICES[beltUpgradeForSale() ? beltLevel : BELT_LEVELS - 2];
}

bool gameBuyBeltUpgrade() {
    if (!beltUpgradeUnlocked() || !beltUpgradeForSale() || money < beltUpgradePrice()) {
        return false;
    }
    money -= beltUpgradePrice();
    beltLevel++;
    gameDirty = true;
    return true;
}

bool gameBlast(int x, int y) {
    if (!isRowOwned(y) || getTileAt(x, y) != MAP_STONE) {
        return false;
    }
    if (dynamite == 0) {
        refuse("No dynamite: buy in the shop");
        return false;
    }
    dynamite--;
    mapBlast(x, y);
    sfx(Sfx::Blast);
    gameDirty = true;
    return true;
}

// Price of each land purchase, in order: $400, then each one half as dear again (x1.5), to the nearest $50.
// The first one takes a while, not the first few coal; the far end of the plot takes real work.
static const uint16_t LAND_PRICES[] = {400, 600, 900, 1350, 2050, 3050, 4550, 6850, 10250};
#define LAND_PRICE_COUNT (sizeof(LAND_PRICES) / sizeof(LAND_PRICES[0]))

bool landForSale() {
    return currentMapHeight < MAP_MAX_HEIGHT;
}

uint16_t landPrice() {
    unsigned bought = (currentMapHeight - MAP_START_HEIGHT) / MAP_LAND_STEP;
    return LAND_PRICES[bought < LAND_PRICE_COUNT ? bought : LAND_PRICE_COUNT - 1];
}

bool gameBuyLand() {
    if (!landForSale() || money < landPrice()) {
        return false;
    }
    money -= landPrice();
    gameDirty = true;
    currentMapHeight = currentMapHeight + MAP_LAND_STEP > MAP_MAX_HEIGHT ? MAP_MAX_HEIGHT : currentMapHeight + MAP_LAND_STEP;
    discoverOre(true);
    return true;
}

bool contractActive() {
    return contract != CONTRACT_NONE;
}

uint8_t contractItem() {
    return contractActive() ? CONTRACTS[contract].item : ITEM_NONE;
}

uint16_t contractDelivered() {
    return contractProgress;
}

uint16_t contractAmount() {
    return contractActive() ? CONTRACTS[contract].amount : 0;
}
