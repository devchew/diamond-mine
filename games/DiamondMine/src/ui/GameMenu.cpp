#include <mine/ui/Dialog.h>
#include <mine/ui/Menu.h>
#include "../game/SaveGame.h"

static void saveFromMenu() {
    saveGameNow();
    dialogToast("Game saved");
}

const MenuItem MENU[] = {
    {"Save game", nullptr, saveFromMenu, false},
    MENU_SETTINGS,
    {"New game", nullptr, newGame, true},
};
const uint8_t menuRows = sizeof(MENU) / sizeof(MENU[0]);
