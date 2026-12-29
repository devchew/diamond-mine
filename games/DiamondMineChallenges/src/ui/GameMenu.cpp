#include <mine/ui/Menu.h>
#include "../game/Game.h"
#include "ChallengeList.h"

const MenuItem MENU[] = {
    {"Challenges", nullptr, openChallengeList, false},
    {"Clear plot", nullptr, gameClear, true},
    MENU_SETTINGS,
};
const uint8_t menuRows = sizeof(MENU) / sizeof(MENU[0]);
