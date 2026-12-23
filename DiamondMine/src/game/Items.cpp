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
    uint16_t price;
    uint8_t smeltsTo;
    uint8_t crushesTo;
};

// Raw ore sells cheap; every step of processing makes it worth more.
static const ItemInfo ITEMS[ITEM_TYPE_COUNT] = {
    // name, price, smelts to, crushes to
    {"Nothing", 0, ITEM_NONE, ITEM_NONE},                  // ITEM_NONE
    {"Coal", 2, ITEM_NONE, ITEM_NONE},                     // ITEM_COAL
    {"Iron ore", 3, ITEM_IRON_BAR, ITEM_NONE},             // ITEM_IRON_ORE
    {"Copper ore", 4, ITEM_COPPER_BAR, ITEM_NONE},         // ITEM_COPPER_ORE
    {"Iron bar", 12, ITEM_NONE, ITEM_NONE},                // ITEM_IRON_BAR
    {"Copper bar", 16, ITEM_NONE, ITEM_NONE},              // ITEM_COPPER_BAR
    {"Diamond", 1000, ITEM_NONE, ITEM_NONE},               // ITEM_DIAMOND
    {"Silver ore", 5, ITEM_NONE, ITEM_CRUSHED_SILVER},     // ITEM_SILVER_ORE: crushed first
    {"Crushed silver", 9, ITEM_SILVER_BAR, ITEM_NONE},     // ITEM_CRUSHED_SILVER
    {"Silver bar", 35, ITEM_NONE, ITEM_NONE},              // ITEM_SILVER_BAR
};

const char *itemName(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? ITEMS[itemType].name : "Unknown";
}

uint16_t itemPrice(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? ITEMS[itemType].price : 0;
}

uint8_t smeltResult(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? ITEMS[itemType].smeltsTo : ITEM_NONE;
}

uint8_t crushResult(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? ITEMS[itemType].crushesTo : ITEM_NONE;
}
