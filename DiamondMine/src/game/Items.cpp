#include "Items.h"
#include "../sprites/items.h"

const uint8_t *const SPR_ITEMS[ITEM_TYPE_COUNT] = {
    nullptr,            // ITEM_NONE
    SPR_COAL,           // ITEM_COAL
    SPR_IRON_ORE,       // ITEM_IRON_ORE
    SPR_COPPER_ROCK,    // ITEM_COPPER_ORE
    SPR_IRON_BAR,       // ITEM_IRON_BAR
    SPR_COPPER_BAR,     // ITEM_COPPER_BAR
    SPR_DIAMOND,        // ITEM_DIAMOND
    SPR_SILVER_ORE,     // ITEM_SILVER_ORE
    SPR_CRUSHED_SILVER, // ITEM_CRUSHED_SILVER
    SPR_SILVER_BAR,     // ITEM_SILVER_BAR
};

struct ItemInfo {
    const char *name;
    uint8_t smeltsTo;
    uint8_t crushesTo;
};

static const ItemInfo ITEMS[ITEM_TYPE_COUNT] = {
    // name, smelts to, crushes to
    {"Nothing", ITEM_NONE, ITEM_NONE},                  // ITEM_NONE
    {"Coal", ITEM_NONE, ITEM_NONE},                     // ITEM_COAL
    {"Iron ore", ITEM_IRON_BAR, ITEM_NONE},             // ITEM_IRON_ORE
    {"Copper ore", ITEM_COPPER_BAR, ITEM_NONE},         // ITEM_COPPER_ORE
    {"Iron bar", ITEM_NONE, ITEM_NONE},                // ITEM_IRON_BAR
    {"Copper bar", ITEM_NONE, ITEM_NONE},              // ITEM_COPPER_BAR
    {"Diamond", ITEM_NONE, ITEM_NONE},               // ITEM_DIAMOND
    {"Silver ore", ITEM_NONE, ITEM_CRUSHED_SILVER},     // ITEM_SILVER_ORE: crushed first
    {"Crushed silver", ITEM_SILVER_BAR, ITEM_NONE},     // ITEM_CRUSHED_SILVER
    {"Silver bar", ITEM_NONE, ITEM_NONE},              // ITEM_SILVER_BAR
};

const char *itemName(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? ITEMS[itemType].name : "Unknown";
}

uint8_t smeltResult(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? ITEMS[itemType].smeltsTo : ITEM_NONE;
}

uint8_t crushResult(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? ITEMS[itemType].crushesTo : ITEM_NONE;
}
