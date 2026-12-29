// Saves mines to pretend SD cards and reads them back, with the game's own code from the file system up: only the
// blocks (sd::) are played here. Run it with scripts/test.sh.
//
// Every card starts with files of somebody else on it. After each save the whole file system is checked, by this
// program and, if there is one, by the system's fsck; and the card is pulled out after every single block written.
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "../games/DiamondMineChallenges/src/card/Fat.h"
#include "../games/DiamondMineChallenges/src/card/SdSpi.h"
#include "../games/DiamondMineChallenges/src/game/MineCard.h"
#include "../games/DiamondMineChallenges/src/game/MineFile.h"
#include "../games/DiamondMineChallenges/src/game/SaveGame.h"
#include <mine/game/Sounds.h>
#include <mine/map/Map.h>
#include <mine/ui/Dialog.h>

ChGameStub chgame;
void dialogToast(const char *) {}
void sfx(Sfx) {}
void blinkLed(uint8_t) {}
void requestSave() {}
void saveGameNow() {}
void initUi() {}
void openChallenge(uint8_t index) { gameOpen(index); }
alignas(4) static uint8_t scratch[1024];
uint8_t *gfx_chunkScratch() { return scratch; }

static int failures = 0;
static std::string where;
#define CHECK(ok, ...)                               \
    do {                                             \
        if (!(ok)) {                                 \
            if (++failures <= 20) {                  \
                printf("  FAIL: %s: ", where.c_str()); \
                printf(__VA_ARGS__);                 \
                printf("\n");                        \
            }                                        \
        }                                            \
    } while (0)

// ---- The card: blocks that were never written are 0.
typedef std::array<uint8_t, 512> Block;
static std::unordered_map<uint32_t, Block> blocks;
static uint32_t blockCount = 0;
static bool inserted = true;
static long writesLeft = -1, readsLeft = -1; // until it is pulled out; -1 = it stays
static long writes = 0, reads = 0;
static std::vector<std::pair<uint32_t, Block>> undo;

static Block get(uint32_t lba) {
    auto it = blocks.find(lba);
    return it == blocks.end() ? Block{} : it->second;
}
static void rollBack(size_t to) {
    for (; undo.size() > to; undo.pop_back()) {
        blocks[undo.back().first] = undo.back().second;
    }
}

namespace sd {
bool init() { return inserted; }
bool read(uint32_t lba, uint8_t *dst) {
    if (!inserted || !readsLeft) {
        return inserted = false;
    }
    readsLeft -= readsLeft > 0;
    reads++;
    CHECK(lba < blockCount, "read past the end of the card, block %u", lba);
    Block b = get(lba);
    memcpy(dst, b.data(), 512);
    return true;
}
bool readSure(uint32_t lba, uint8_t *dst) { return read(lba, dst); }
bool write(uint32_t lba, const uint8_t *src) {
    if (!inserted || !writesLeft) {
        return inserted = false;
    }
    writesLeft -= writesLeft > 0;
    writes++;
    CHECK(lba < blockCount, "written past the end of the card, block %u", lba);
    undo.push_back({lba, get(lba)});
    memcpy(blocks[lba].data(), src, 512);
    return true;
}
} // namespace sd

// ---- Formatting it, and looking at it from outside.
struct Format {
    const char *name;
    bool fat32;
    uint32_t spc, clusters, fats;
    bool mbr;
    enum { Good, Unknown, None } info;
};
struct Volume {
    Format f;
    uint32_t base, fat, fatSecs, root, rootSecs, data;
};
static Volume vol;
static std::map<std::string, std::string> others; // files that were on the card before: path -> what is in them

static void put(Block &b, int at, uint32_t v, int bytes) {
    for (int i = 0; i < bytes; i++) {
        b[at + i] = v >> (8 * i);
    }
}
static uint32_t at(const Block &b, int i, int bytes) {
    uint32_t v = 0;
    while (bytes--) {
        v = v << 8 | b[i + bytes];
    }
    return v;
}
static uint32_t clusterLba(uint32_t c) { return vol.data + (c - 2) * vol.f.spc; }
static uint32_t fatEntry(uint32_t c, uint32_t copy = 0) {
    uint32_t size = vol.f.fat32 ? 4 : 2, off = c * size;
    return at(get(vol.fat + copy * vol.fatSecs + off / 512), off % 512, size) & 0x0FFFFFFF;
}
static void setFatEntry(uint32_t c, uint32_t v) {
    uint32_t size = vol.f.fat32 ? 4 : 2, off = c * size;
    for (uint32_t i = 0; i < vol.f.fats; i++) {
        put(blocks[vol.fat + i * vol.fatSecs + off / 512], off % 512, v, size);
    }
}
static const uint32_t END = 0x0FFFFFFF;

static uint32_t countFree() {
    uint32_t n = 0;
    for (uint32_t c = 2; c < vol.f.clusters + 2; c++) {
        n += fatEntry(c) == 0;
    }
    return n;
}
static void setInfo() {
    if (!vol.f.fat32 || vol.f.info == Format::None) {
        return;
    }
    Block b = {};
    put(b, 0, 0x41615252, 4);
    put(b, 484, 0x61417272, 4);
    put(b, 488, vol.f.info == Format::Good ? countFree() : 0xFFFFFFFF, 4);
    put(b, 492, vol.f.info == Format::Good ? 2 : 0xFFFFFFFF, 4);
    put(b, 508, 0xAA550000, 4);
    blocks[vol.base + 1] = b;
}
static uint32_t rootEntryLba(uint32_t sec) { return vol.f.fat32 ? clusterLba(2) + sec : vol.root + sec; }

// A file from before, its clusters apart from each other, with its entry at `slot` of the root directory.
static void addOther(int slot, const char *name, uint32_t cluster, uint32_t size) {
    std::string text;
    uint32_t c = cluster;
    for (uint32_t done = 0; done < size;) {
        for (uint32_t s = 0; s < vol.f.spc && done < size; s++) {
            Block b;
            for (uint8_t &x : b) {
                x = rand();
                if (done < size) {
                    text += (char)x;
                    done++;
                }
            }
            blocks[clusterLba(c) + s] = b;
        }
        setFatEntry(c, done < size ? c + 2 : END);
        c += 2;
    }
    Block &d = blocks[rootEntryLba(slot / 16)];
    int e = slot % 16 * 32;
    memcpy(&d[e], name, 11);
    d[e + 11] = 0x20;
    put(d, e + 24, 0x5A21, 2);
    put(d, e + 20, cluster >> 16, 2);
    put(d, e + 26, cluster & 0xFFFF, 2);
    put(d, e + 28, size, 4);
    others[std::string("/") + std::string(name, 11)] = text;
}

static void format(const Format &f) {
    blocks.clear();
    undo.clear();
    others.clear();
    inserted = true;
    writesLeft = readsLeft = -1;
    where = f.name;
    vol.f = f;
    const uint32_t reserved = f.fat32 ? 32 : 1;
    vol.base = f.mbr ? 2048 : 0;
    vol.fatSecs = ((f.clusters + 2) * (f.fat32 ? 4 : 2) + 511) / 512;
    vol.rootSecs = f.fat32 ? 0 : 32;
    vol.fat = vol.base + reserved;
    vol.root = vol.fat + f.fats * vol.fatSecs;
    vol.data = vol.root + vol.rootSecs;
    blockCount = vol.data + f.clusters * f.spc;
    const uint32_t total = blockCount - vol.base;

    Block b = {};
    memcpy(&b[0], "\xEB\x58\x90MSDOS5.0", 11);
    put(b, 11, 512, 2);
    b[13] = f.spc;
    put(b, 14, reserved, 2);
    b[16] = f.fats;
    put(b, 17, vol.rootSecs * 16, 2);
    b[21] = 0xF8;
    put(b, 24, 63, 2);
    put(b, 26, 255, 2);
    put(b, 28, vol.base, 4);
    put(b, 32, total, 4);
    if (f.fat32) {
        put(b, 36, vol.fatSecs, 4);
        put(b, 44, 2, 4);
        put(b, 48, f.info == Format::None ? 0xFFFF : 1, 2);
        b[64] = 0x80;
        b[66] = 0x29;
        memcpy(&b[71], "NO NAME    FAT32   ", 19);
    } else {
        put(b, 22, vol.fatSecs, 2);
        b[36] = 0x80;
        b[38] = 0x29;
        memcpy(&b[43], "NO NAME    FAT16   ", 19);
    }
    put(b, 510, 0xAA55, 2);
    blocks[vol.base] = b;
    if (f.mbr) {
        Block m = {};
        m[446 + 4] = f.fat32 ? 0x0C : 0x06;
        put(m, 446 + 8, vol.base, 4);
        put(m, 446 + 12, total, 4);
        put(m, 510, 0xAA55, 2);
        blocks[0] = m;
    }
    setFatEntry(0, 0x0FFFFFF8);
    setFatEntry(1, END);
    if (f.fat32) {
        setFatEntry(2, END);
    }
    Block &d = blocks[rootEntryLba(0)];
    memcpy(&d[0], "MY CARD    ", 11);
    d[11] = 0x08; // the volume label
    addOther(1, "KEEP    DAT", 5, 3 * f.spc * 512 + 100);
    addOther(3, "02-00077TXT", 20, 300); // like one of ours, but not in our folder
    d[2 * 32] = 0xE5;                    // a deleted one between them
    setInfo();
}

// Reads the whole file system. Clusters in use that belong to nothing are allowed up to `lost`; nothing else is.
static std::map<std::string, std::string> files;
static uint32_t checkCard(uint32_t lost, bool pulled) {
    files.clear();
    std::vector<uint8_t> used(vol.f.clusters + 2, 0);
    auto chain = [&](uint32_t c, const std::string &of) {
        std::vector<uint32_t> cs;
        while (true) {
            if (c < 2 || c >= vol.f.clusters + 2) {
                CHECK(false, "the chain of %s leads to cluster %u", of.c_str(), c);
                break;
            }
            if (used[c]++) {
                CHECK(false, "cluster %u of %s is used twice", c, of.c_str());
                break;
            }
            cs.push_back(c);
            uint32_t n = fatEntry(c);
            if (n >= (vol.f.fat32 ? 0x0FFFFFF8u : 0xFFF8u)) {
                break;
            }
            c = n;
        }
        return cs;
    };
    std::vector<std::pair<std::string, uint32_t>> dirs = {{"/", vol.f.fat32 ? 2 : 0}};
    for (size_t i = 0; i < dirs.size(); i++) {
        const std::string path = dirs[i].first;
        std::vector<uint32_t> secs;
        if (!dirs[i].second) {
            for (uint32_t s = 0; s < vol.rootSecs; s++) {
                secs.push_back(vol.root + s);
            }
        } else {
            for (uint32_t c : chain(dirs[i].second, path)) {
                for (uint32_t s = 0; s < vol.f.spc; s++) {
                    secs.push_back(clusterLba(c) + s);
                }
            }
        }
        bool ended = false;
        int n = 0;
        for (uint32_t s : secs) {
            const Block b = get(s);
            for (int e = 0; e < 512; e += 32, n++) {
                ended |= b[e] == 0;
                if (ended) {
                    CHECK(b[e] == 0, "an entry after the end of %s", path.c_str());
                    continue;
                }
                if (b[e] == 0xE5 || b[e + 11] & 8) {
                    continue;
                }
                const std::string name((const char *)&b[e], 11);
                const uint32_t c = at(b, e + 26, 2) | at(b, e + 20, 2) << 16, size = at(b, e + 28, 4);
                if (path != "/" && n < 2) {
                    CHECK(name == (n ? "..         " : ".          ") && c == (n ? 0 : dirs[i].second), "%s starts wrong", path.c_str());
                    continue;
                }
                CHECK(at(b, e + 24, 2) != 0, "%s has no date", name.c_str());
                if (b[e + 11] & 0x10) {
                    CHECK(size == 0, "the folder %s has a size", name.c_str());
                    dirs.push_back({path + name + "/", c});
                    continue;
                }
                CHECK(!files.count(path + name), "two files %s", (path + name).c_str());
                std::vector<uint32_t> cs = chain(c, name);
                CHECK(cs.size() == (size + vol.f.spc * 512 - 1) / (vol.f.spc * 512), "%s is not as long as it says", name.c_str());
                std::string text;
                for (uint32_t cc : cs) {
                    for (uint32_t k = 0; k < vol.f.spc && text.size() < size; k++) {
                        const Block x = get(clusterLba(cc) + k);
                        text.append((const char *)x.data(), std::min<size_t>(512, size - text.size()));
                    }
                }
                files[path + name] = text;
            }
        }
    }
    uint32_t inUse = 0, orphans = 0;
    for (uint32_t c = 2; c < vol.f.clusters + 2; c++) {
        inUse += fatEntry(c) != 0;
        orphans += fatEntry(c) != 0 && !used[c];
        CHECK(!used[c] || fatEntry(c) != 0, "cluster %u is in use but marked free", c);
    }
    CHECK(orphans <= lost, "%u clusters are lost", orphans);
    if (!pulled) {
        for (uint32_t i = 1; i < vol.f.fats; i++) {
            for (uint32_t s = 0; s < vol.fatSecs; s++) {
                CHECK(get(vol.fat + s) == get(vol.fat + i * vol.fatSecs + s), "the copies of the FAT are not the same");
            }
        }
        if (vol.f.fat32 && vol.f.info == Format::Good) {
            CHECK(at(get(vol.base + 1), 488, 4) == vol.f.clusters - inUse, "FSInfo counts the free clusters wrong");
        }
    }
    for (auto &o : others) {
        CHECK(files.count(o.first) && files[o.first] == o.second, "%s was damaged", o.first.c_str());
    }
    return orphans;
}

// The system's own check of the volume, if there is one: fsck_msdos (macOS) or fsck.fat (Linux).
static std::string imagePath;
static bool fsck() {
    static const char *const TOOLS[] = {"/sbin/fsck_msdos -n", "/sbin/fsck.fat -n", "/usr/sbin/fsck.fat -n"};
    for (const char *tool : TOOLS) {
        const std::string t = tool;
        FILE *there = fopen(t.substr(0, t.find(' ')).c_str(), "r");
        if (!there) {
            continue;
        }
        fclose(there);
        FILE *out = fopen(imagePath.c_str(), "wb"); // new and empty: what is not written stays a hole of 0s
        for (auto &b : blocks) {
            if (b.first >= vol.base) {
                fseek(out, (long)(b.first - vol.base) * 512, SEEK_SET);
                fwrite(b.second.data(), 512, 1, out);
            }
        }
        const Block last = get(blockCount - 1);
        fseek(out, (long)(blockCount - 1 - vol.base) * 512, SEEK_SET);
        fwrite(last.data(), 512, 1, out);
        fclose(out);
        const std::string command = t + " '" + imagePath + "' > '" + imagePath + ".log' 2>&1";
        const int rc = system(command.c_str());
        std::string log;
        if (FILE *l = fopen((imagePath + ".log").c_str(), "r")) {
            char line[256];
            while (fgets(line, sizeof(line), l)) {
                log += line;
            }
            fclose(l);
        }
        CHECK(rc == 0, "%s says:\n%s", tool, log.c_str());
        remove(imagePath.c_str());
        remove((imagePath + ".log").c_str());
        return true;
    }
    return false;
}

// ---- The game.
static void frame2() {
    updateCard(); // the frame that says to wait
    CHECK(cardState == CardState::Busy, "it does not wait for a frame");
    updateCard();
}

// Finishes First shift with another mine each time: `n` in belts of no use.
static void finishMine(uint32_t n) {
    gameOpen(0);
    CHECK(gameBuild(6, 3, ENTITY_DRILL) && gameBuild(6, 2, ENTITY_CONVEYOR), "cannot build the mine");
    setEntityDirection(*getEntityAt(6, 3), 0);
    setEntityDirection(*getEntityAt(6, 2), 0);
    for (int x = 0; n; x++, n >>= 2) {
        if (n & 3) {
            gameBuild(x % 5, 4 + x / 5, ENTITY_CONVEYOR);
            setEntityDirection(*getEntityAt(x % 5, 4 + x / 5), n & 3);
        }
    }
    gameStart();
    updateGame(255);
    for (int i = 0; i < 100 && phase == Phase::Run; i++) {
        updateGame(255);
    }
    CHECK(phase == Phase::Done, "the mine does not get there");
}
static std::string fileName(uint32_t number) {
    char name[32];
    snprintf(name, sizeof(name), "/DMINE      /01-%05uTXT", number);
    return name;
}
static std::string mineText() {
    char text[MINE_FILE_MAX + 1];
    return std::string(text, mineToText(text, gameResult()));
}

static const Format FORMATS[] = {
    {"FAT16", false, 4, 5000, 2, true, Format::None},
    {"FAT16, one FAT, no partitions, 32 KB clusters", false, 64, 4100, 1, false, Format::None},
    {"FAT32", true, 1, 66000, 2, true, Format::Good},
    {"FAT32, no partitions, 4 KB clusters", true, 8, 66000, 2, false, Format::Good},
    {"FAT32, 32 KB clusters, free clusters not known", true, 64, 70000, 2, true, Format::Unknown},
    {"FAT32, no FSInfo", true, 1, 66000, 1, true, Format::None},
};

static void saveAndLook(const Format &f, bool &checked) {
    format(f);
    const uint32_t N = 40; // more than one cluster of the folder with 512 B ones
    std::vector<std::string> texts;
    for (uint32_t n = 1; n <= N; n++) {
        finishMine(n);
        frame2();
        CHECK(cardState == CardState::Ok && cardNumber == n, "mine %u: state %d, number %u", n, (int)cardState, cardNumber);
        texts.push_back(mineText());
        checkCard(0, false);
        CHECK(files[fileName(n)] == texts.back(), "mine %u is not what was built", n);
    }
    CHECK(files.size() == others.size() + N, "there are %zu files", files.size());
    if (!f.fat32 || f.info != Format::None) { // fsck_msdos refuses a FAT32 without FSInfo even when freshly formatted
        checked = fsck();
    }

    // The same mine once more is not saved again.
    long before = writes;
    cardSaveMine();
    frame2();
    CHECK(cardState == CardState::Known && writes == before, "the same mine was saved twice");

    // The list, newest first, and each one on the plot.
    for (uint32_t first = 0; first < N; first += CARD_ROWS) {
        cardListMines(0, first);
        frame2();
        CHECK(cardState == CardState::Ok && cardCount == N, "the list: state %d, %u mines", (int)cardState, cardCount);
        for (uint32_t i = 0; i < CARD_ROWS; i++) {
            CHECK(cardRows[i].number == N - first - i, "row %u is mine %u", first + i, cardRows[i].number);
            CHECK(cardRows[i].result.time && cardRows[i].result.cost >= 28, "row %u has no result", first + i);
        }
    }
    cardListMines(1, 0);
    frame2();
    CHECK(cardState == CardState::Ok && cardCount == 0, "another challenge has mines");
    gameOpen(3); // what the player works on
    for (uint32_t n = 1; n <= N; n += 13) {
        cardOpenMine(0, n);
        frame2();
        CHECK(cardState == CardState::Ok && watching && currentChallenge == 0, "mine %u does not open", n);
        const Record best = records[0];
        records[0] = Record{UINT16_MAX, UINT16_MAX};
        gameStart();
        while (phase == Phase::Run) {
            updateGame(4);
        }
        CHECK(mineText() == texts[n - 1], "mine %u runs in another time than when it was saved", n);
        CHECK(records[0].cost == UINT16_MAX && cardState == CardState::Ok, "looking at a mine set a record or saved it");
        records[0] = best;
        watchLeave();
        CHECK(!watching && currentChallenge == 3, "the player's own challenge does not come back");
    }
    cardOpenMine(0, 5);
    frame2();
    watchKeep();
    CHECK(!watching && currentChallenge == 0 && phase == Phase::Design, "the mine was not taken over");
    before = writes;
    cardSaveMine();
    frame2();
    CHECK(cardState == CardState::Known && writes == before, "a loaded mine was saved again");
}

// Pulls the card out after each block written, and each one read, while a mine is saved.
static void pullOut(const Format &f, uint32_t saved, uint32_t &points) {
    format(f);
    for (uint32_t n = 1; n <= saved; n++) {
        finishMine(n);
        frame2();
    }
    const std::map<std::string, std::string> mine = (checkCard(0, false), files);
    finishMine(200 + saved);
    frame2(); // once whole, to see how much there is to do
    rollBack(0);
    // undo starts at the format: put the mines back
    for (uint32_t n = 1; n <= saved; n++) {
        finishMine(n);
        frame2();
    }
    const size_t mark = undo.size();
    for (int reading = 0; reading < 2; reading++) {
        for (long k = 0;; k++) {
            finishMine((reading ? 600 : 300) + saved); // not the one saved last
            (reading ? readsLeft : writesLeft) = k;
            frame2();
            const bool done = cardState == CardState::Ok;
            readsLeft = writesLeft = -1;
            inserted = true;
            points++;
            where = std::string(f.name) + (reading ? ", pulled out after read " : ", pulled out after write ") + std::to_string(k);
            CHECK(done || cardState == CardState::Failed || cardState == CardState::NoCard, "state %d", (int)cardState);
            checkCard(done ? 0 : 2, !done);
            for (auto &m : mine) {
                CHECK(files[m.first] == m.second, "%s was damaged", m.first.c_str());
            }
            if (done) {
                CHECK(files.count(fileName(saved + 1)), "saved, but it is not there");
                break;
            }
            // Back in the slot, the next save goes well.
            finishMine(400 + saved + k);
            frame2();
            CHECK(cardState == CardState::Ok, "then the next save fails, too: state %d", (int)cardState);
            checkCard(2, true);
            CHECK(files[fileName(cardNumber)] == mineText(), "the next mine is not what was built");
            rollBack(mark);
        }
        rollBack(mark);
    }
}

static void full() {
    // No free cluster at all, then just one: not enough for the folder and the file.
    for (uint32_t left = 0; left < 3; left++) {
        format(FORMATS[left == 1 ? 0 : 2]);
        where += ", " + std::to_string(left) + " clusters free";
        uint32_t skip = left;
        for (uint32_t c = 2; c < vol.f.clusters + 2; c++) {
            if (!fatEntry(c) && !(skip && skip--)) {
                setFatEntry(c, END);
            }
        }
        setInfo();
        finishMine(1000 + left);
        frame2();
        CHECK(cardState == (left < 2 ? CardState::Full : CardState::Ok), "state %d", (int)cardState);
        checkCard(vol.f.clusters, false);
        if (left == 2) {
            CHECK(files[fileName(1)] == mineText(), "the last mine to fit is not there");
        }
    }
    // The root directory of FAT16 has no room for our folder.
    format(FORMATS[0]);
    where += ", full root directory";
    for (uint32_t s = 0; s < vol.rootSecs; s++) {
        for (int e = 0; e < 512; e += 32) {
            Block &b = blocks[vol.root + s];
            if (!b[e] || b[e] == 0xE5) {
                memcpy(&b[e], "LABEL      ", 11);
                b[e + 11] = 0x0F;
            }
        }
    }
    finishMine(1100);
    long before = writes;
    frame2();
    CHECK(cardState == CardState::Full && writes == before, "state %d", (int)cardState);
    checkCard(0, false);
}

static void many() {
    format(FORMATS[2]);
    where = "300 mines";
    for (uint32_t n = 1; n <= 300; n++) {
        finishMine(2000 + n);
        frame2();
        CHECK(cardState == CardState::Ok && cardNumber == n, "mine %u: state %d", n, (int)cardState);
    }
    checkCard(0, false);
    fsck();
    cardListMines(0, 295);
    frame2();
    CHECK(cardCount == 300 && cardRows[0].number == 5 && cardRows[4].number == 1, "the last page is wrong");
    cardOpenMine(0, 260);
    frame2();
    CHECK(cardState == CardState::Ok && watching, "mine 260 does not open");
    watchLeave();

    // Number 99999 is the last one.
    for (auto &b : blocks) {
        for (int e = 0; e < 512; e += 32) {
            if (!memcmp(&b.second[e], "01-00300TXT", 11)) {
                memcpy(&b.second[e], "01-99999TXT", 11);
            }
        }
    }
    finishMine(2500);
    frame2();
    CHECK(cardState == CardState::Full, "saved after number 99999: state %d", (int)cardState);
}

static void strangeCards() {
    where = "no card";
    inserted = false;
    finishMine(3000);
    frame2();
    CHECK(cardState == CardState::NoCard, "state %d", (int)cardState);

    format(FORMATS[2]);
    where = "exFAT";
    Block x = {};
    memcpy(&x[0], "\xEB\x76\x90"
                  "EXFAT   ",
           11);
    put(x, 510, 0xAA55, 2);
    blocks[vol.base] = x;
    blocks[0][446 + 4] = 0x07;
    long before = writes;
    cardSaveMine();
    frame2();
    CHECK(cardState == CardState::NoFormat && writes == before, "state %d", (int)cardState);
    blocks.clear();
    where = "a blank card";
    cardSaveMine();
    frame2();
    CHECK(cardState == CardState::NoFormat && writes == before, "state %d", (int)cardState);

    // A folder that goes round, or leads out of the card: nothing is written, and it ends.
    for (uint32_t to : {0u, 1u, 0x0ABCDEFu}) {
        format(FORMATS[2]);
        where = "a damaged folder";
        for (uint32_t n = 1; n <= 20; n++) {
            finishMine(3000 + n);
            frame2();
        }
        uint32_t c = 0;
        for (auto &b : blocks) {
            for (int e = 0; e < 512; e += 32) {
                if (!memcmp(&b.second[e], "DMINE      ", 11)) {
                    c = at(b.second, e + 26, 2) | at(b.second, e + 20, 2) << 16;
                }
            }
        }
        setFatEntry(c, to ? to : c);
        finishMine(3100);
        before = writes;
        frame2();
        CHECK(cardState == CardState::Failed && writes == before, "to %u: state %d", to, (int)cardState);
    }
}

// The text, as somebody may have changed it.
static void texts() {
    where = "the text";
    for (uint8_t c = 0; c < challengeCount; c++) {
        gameOpen(c);
        for (int y = LOADING_BAY_ROWS; y < currentMapHeight; y++) {
            for (int x = 0; x < MAP_TILES_WIDTH; x++) {
                static const uint8_t TYPES[] = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_CRUSHER, ENTITY_SPLITTER};
                placeEntity(x, y, TYPES[rand() % 5], rand() % 4); // where it can stand
            }
        }
        char text[MINE_FILE_MAX + 1];
        const uint16_t size = mineToText(text, Record{gameCost(), 1234});
        const uint32_t hash = mineHash();
        const uint16_t cost = gameCost();
        Record r = {};
        CHECK(mineFromText(text, size, c, r, false) && r.cost == cost && r.time == 1234, "%s does not read back", CHALLENGES[c].name);
        gameOpen(c);
        CHECK(mineHash() != hash, "an empty plot has the hash of a full one");
        CHECK(mineFromText(text, size, c, r, true) && mineHash() == hash, "%s is not built the same", CHALLENGES[c].name);
        for (uint16_t cut = 0; cut + 2 < size; cut++) { // the last two may be a blank and the end of the line
            CHECK(!mineFromText(text, cut, c, r, false), "%s cut off at %u is taken", CHALLENGES[c].name, cut);
        }
        CHECK(!mineFromText(text, size, (c + 1) % challengeCount, r, false), "taken for another challenge");
        CHECK(!mineFromText(text, MINE_FILE_MAX + 1, c, r, false), "too long a file is taken");
        // Any one byte changed, to anything: whatever it says, it must not do harm.
        for (int i = 0; i < 20000; i++) {
            char bad[MINE_FILE_MAX];
            memcpy(bad, text, size);
            bad[rand() % size] = rand();
            gameOpen(c);
            mineFromText(bad, size, c, r, true);
        }
    }
    Record r;
    auto reads = [&](std::string t) { return mineFromText(t.data(), t.size(), 0, r, false); };
    CHECK(reads("DMINE 1\r\n01 x\r\ncost 1\r\ntime 9\r\n. . . . . . . .\r\n. . . . . . b^.\r\n. . . . . . . .\r\n. . . . . . . .") && r.cost == 3,
          "Windows line ends or cut off blanks are not taken");
    const std::string rows = ". . . . . . . . \n. . . . . . . . \n. . . . . . . . \n. . . . . . . . \n";
    CHECK(reads("DMINE 1\n01 x\ncost 1\ntime 9\n" + rows), "an empty mine is not taken");
    CHECK(!reads("DMINE 2\n01 x\ncost 1\ntime 9\n" + rows), "another version is taken");
    CHECK(!reads("DMINE 1\n01 x\ncost 1\ntime 0\n" + rows), "a time of 0 is taken");
    CHECK(!reads("DMINE 1\n01 x\ncost 1\ntime 70000\n" + rows), "too long a time is taken");

    // On the card: a damaged one shows in the list, and one that cannot be built brings the player's mine back.
    format(FORMATS[0]);
    where = "damaged files";
    finishMine(4000);
    frame2();
    finishMine(4001);
    frame2();
    for (auto &b : blocks) {
        if (memcmp(&b.second[0], "DMINE 1\n", 8)) {
            continue;
        }
        std::string t((const char *)&b.second[0], 512);
        size_t rowsAt = t.find('\n', t.find("time")) + 1;
        if (t.find("time") == std::string::npos) {
            continue;
        }
        static int nth = 0;
        b.second[rowsAt] = nth++ ? '?' : 'D'; // a drill with no ore under it, in the one
        b.second[rowsAt + 1] = '^';
    }
    cardListMines(0, 0);
    frame2();
    CHECK(cardState == CardState::Ok && cardCount == 2, "state %d", (int)cardState);
    CHECK((cardRows[0].result.time == 0) != (cardRows[1].result.time == 0), "the damaged file is not told from the other");
    gameOpen(5);
    for (int i = 0; i < 2; i++) {
        cardOpenMine(0, 1 + i);
        frame2();
        CHECK(cardState == CardState::Damaged && !watching && currentChallenge == 5, "mine %d: state %d", 1 + i, (int)cardState);
    }
    cardOpenMine(0, 9);
    frame2();
    CHECK(cardState == CardState::Failed && !watching, "a mine that is not there opens");
}

int main(int, char **argv) {
    imagePath = std::string(argv[0]) + ".img";
    bool checked = false;
    for (const Format &f : FORMATS) {
        saveAndLook(f, checked);
    }
    uint32_t points = 0;
    for (const Format &f : FORMATS) {
        pullOut(f, 0, points); // the folder is made, too
        pullOut(f, f.spc == 1 ? 14 : 2, points); // 14: the folder's cluster is full
    }
    full();
    many();
    strangeCards();
    texts();
    printf("Cards: %zu formats, pulled out at %u points%s\n", sizeof(FORMATS) / sizeof(FORMATS[0]), points,
           checked ? ", checked with fsck" : " (no fsck here: only this program's own check)");
    printf(failures ? "%d FAILED\n" : "All cards OK\n", failures);
    return failures != 0;
}
