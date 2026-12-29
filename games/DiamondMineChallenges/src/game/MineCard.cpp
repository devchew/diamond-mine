#include "MineCard.h"
#include "MineFile.h"
#include "SaveGame.h"
#include "../card/Fat.h"
#include "../card/SdSpi.h"
#include "../ui/Ui.h"
#include <string.h>

CardState cardState = CardState::None;
uint32_t cardNumber = 0;
CardRow cardRows[CARD_ROWS];
uint16_t cardCount = 0;

enum class Request : uint8_t {
    None,
    Save,
    List,
    Open,
};
static Request request = Request::None;
static bool shown = false;       // a frame has gone out since it was asked for: it says to wait
static uint8_t requestChallenge;
static uint16_t requestFirst;
static uint32_t onCard = 0;      // mineHash of the mine last saved or loaded
static uint8_t workedOn = CHALLENGE_NONE; // while watching: the challenge to go back to

static const char FOLDER[] = "DMINE      ";
#define NUMBER_DIGITS 5
#define NUMBER_MAX 99999

static void ask(Request what) {
    request = what;
    shown = false;
    cardState = CardState::Busy;
}

void cardSaveMine() {
    ask(Request::Save);
}

void cardListMines(uint8_t index, uint16_t first) {
    requestChallenge = index;
    requestFirst = first;
    ask(Request::List);
}

void cardOpenMine(uint8_t index, uint32_t number) {
    requestChallenge = index;
    cardNumber = number;
    ask(Request::Open);
}

// The name of a file as the directory has it: "WW-NNNNNTXT".
static void nameOf(char name[11], uint8_t index, uint32_t number) {
    name[0] = '0' + (index + 1) / 10;
    name[1] = '0' + (index + 1) % 10;
    name[2] = '-';
    for (int i = 2 + NUMBER_DIGITS; i > 2; i--) {
        name[i] = '0' + number % 10;
        number /= 10;
    }
    memcpy(name + 3 + NUMBER_DIGITS, "TXT", 3);
}

// Going through the folder, for the mines of one challenge.
struct Search {
    uint8_t index;
    uint32_t number;  // look for this one ...
    fat::File found;  // ... which is here; size 0 = there is none
    uint32_t highest; // of all numbers
    uint32_t count;
    uint32_t from;    // the first one, in the order of the folder, to put into `rows`, if not nullptr
    CardRow *rows;
    fat::File *files; // of `rows`
};

static void onFile(const char *name, const fat::File &f, void *ctx) {
    Search &s = *(Search *)ctx;
    uint32_t number = 0;
    for (int i = 3; i < 3 + NUMBER_DIGITS; i++) {
        uint32_t digit = (uint8_t)(name[i] - '0');
        if (digit > 9) {
            return;
        }
        number = number * 10 + digit;
    }
    char expected[11];
    nameOf(expected, s.index, number);
    if (memcmp(name, expected, sizeof(expected))) {
        return;
    }
    if (number == s.number) {
        s.found = f;
    }
    if (number > s.highest) {
        s.highest = number;
    }
    uint32_t row = s.count++ - s.from;
    if (s.rows && row < CARD_ROWS) {
        s.rows[row].number = number;
        s.files[row] = f;
    }
}

static CardState stateOf(int8_t err) {
    return err == fat::OK        ? CardState::Ok
           : err == fat::E_NOFS  ? CardState::NoFormat
           : err == fat::E_FULL  ? CardState::Full
                                 : CardState::Failed;
}

static CardState saveMine(const fat::File &dir, uint8_t *buf, char *text) {
    Search s = {};
    s.index = currentChallenge;
    int8_t err = fat::list(dir, onFile, &s, buf);
    if (err) {
        return stateOf(err);
    }
    if (s.highest == NUMBER_MAX) {
        return CardState::Full;
    }
    cardNumber = s.highest + 1;
    char name[11];
    nameOf(name, currentChallenge, cardNumber);
    memset(text, 0, MINE_FILE_MAX);
    uint16_t size = mineToText(text, gameResult());
    err = fat::create(dir, name, (const uint8_t *)text, size, buf);
    if (!err) {
        onCard = mineHash();
    }
    return stateOf(err);
}

static CardState listPage(const fat::File &dir, uint8_t *buf) {
    // The folder has the oldest first. Where the page starts follows from how many there are: guess that there are as
    // many as the last time, and if not, go through once more.
    fat::File files[CARD_ROWS];
    uint32_t rows;
    for (uint32_t tries = 2;; tries--) {
        uint32_t end = cardCount > requestFirst ? cardCount - requestFirst : 0;
        rows = end < CARD_ROWS ? end : CARD_ROWS;
        Search s = {};
        s.index = requestChallenge;
        s.from = end - rows;
        s.rows = cardRows;
        s.files = files;
        int8_t err = fat::list(dir, onFile, &s, buf);
        if (err) {
            return stateOf(err);
        }
        if (s.count == cardCount) {
            break;
        }
        cardCount = s.count;
        if (!tries) {
            return CardState::Failed; // cannot be: the same card has told two things
        }
    }
    for (uint32_t i = 0; i < rows; i++) {
        int8_t err = files[i].size ? fat::read(files[i], buf) : (int8_t)fat::E_CHAIN;
        if (err == fat::E_CARD) {
            return CardState::Failed;
        }
        Record &r = cardRows[i].result;
        if (err || !mineFromText((const char *)buf, files[i].size, requestChallenge, r, false)) {
            r.time = 0;
        }
    }
    for (uint32_t i = 0; i < rows / 2; i++) { // the newest first
        CardRow row = cardRows[i];
        cardRows[i] = cardRows[rows - 1 - i];
        cardRows[rows - 1 - i] = row;
    }
    return CardState::Ok;
}

static CardState openMine(const fat::File &dir, uint8_t *buf) {
    Search s = {};
    s.index = requestChallenge;
    s.number = cardNumber;
    int8_t err = fat::list(dir, onFile, &s, buf);
    if (!err && s.found.size) {
        err = fat::read(s.found, buf);
    }
    if (err) {
        return stateOf(err);
    }
    if (!s.found.size) {
        return CardState::Failed; // another card
    }
    // The player's own mine makes room: it is in the save (openChallengeList), and watchLeave gets it back.
    workedOn = currentChallenge;
    watching = true;
    gameOpen(requestChallenge);
    initUi();
    Record r;
    if (!mineFromText((const char *)buf, s.found.size, requestChallenge, r, true)) {
        watchLeave();
        return CardState::Damaged;
    }
    return CardState::Ok;
}

void watchLeave() {
    gameStop();
    watching = false;
    if (workedOn != CHALLENGE_NONE) {
        openChallenge(workedOn);
    } else {
        currentChallenge = CHALLENGE_NONE;
    }
}

void watchKeep() {
    gameStop();
    watching = false;
    onCard = mineHash();
    saveGameNow();
}

void updateCard() {
    if (request == Request::None) {
        return;
    }
    if (!shown) {
        shown = true;
        return;
    }
    const Request what = request;
    request = Request::None;
    if (what == Request::Save && mineHash() == onCard) {
        cardState = CardState::Known;
        return;
    }
    // From the start each time: the card may have been changed for another one.
    if (!sd::init()) {
        cardState = CardState::NoCard;
        return;
    }
    uint8_t *buf = gfx_chunkScratch(); // 1 KB: a block, and the text of a mine
    fat::File dir;
    int8_t err = fat::mount(buf);
    if (!err) {
        err = what == Request::Save ? fat::folderOrNew(FOLDER, dir, buf) : fat::folder(FOLDER, dir, buf);
    }
    if (what == Request::List && err == fat::E_NOTFOUND) {
        cardCount = 0;
        cardState = CardState::Ok; // nothing was ever saved
    } else if (err) {
        cardState = stateOf(err);
    } else if (what == Request::Save) {
        cardState = saveMine(dir, buf, (char *)buf + 512);
    } else if (what == Request::List) {
        cardState = listPage(dir, buf);
    } else {
        cardState = openMine(dir, buf);
    }
}
