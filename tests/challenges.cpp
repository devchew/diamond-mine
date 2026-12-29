// Plays every challenge on a computer, with the game's own machines, map and rules, to check that it can be
// done and that its stars are within reach. Run it with scripts/test.sh, after any change to Challenges.cpp or
// to the machines; for a new challenge it tells what to put in as starCost and starTime.
//
// The mines it plays are found by a simple search: the cheapest one is a single drill with the shortest way to
// a ramp; a fast one adds drill after drill, at random, as long as each makes the mine faster.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <queue>
#include <random>
#include <vector>

#include "../games/DiamondMineChallenges/src/game/Game.h"
#include <mine/game/Items.h>
#include "../games/DiamondMineChallenges/src/game/MineCard.h"
#include "../games/DiamondMineChallenges/src/game/SaveGame.h"
#include <mine/game/Sounds.h>
#include <mine/map/Map.h>
#include <mine/ui/Dialog.h>

ChGameStub chgame;
static const char *lastToast = "";
void dialogToast(const char *text) { lastToast = text; }
void sfx(Sfx) {}
void blinkLed(uint8_t) {}
void requestSave() {}
void saveGameNow() {}
void cardSaveMine() {}

static int failures = 0;
#define CHECK(ok, ...)                      \
    do {                                    \
        if (!(ok)) {                        \
            failures++;                     \
            printf("  FAIL: " __VA_ARGS__); \
            printf("\n");                   \
        }                                   \
    } while (0)

struct Placed {
    int x, y;
    uint8_t type, direction;
};
typedef std::vector<Placed> Mine;

static const int W = MAP_TILES_WIDTH, H = MAP_MAX_HEIGHT;
static std::mt19937 rng(1);

// The ore that ends up as `item`, and the machines on the way, in order.
static uint8_t oreFor(uint8_t item, std::vector<uint8_t> &machines) {
    for (uint8_t from = 1; from < ITEM_TYPE_COUNT; from++) {
        uint8_t machine = smeltResult(from) == item ? ENTITY_SMELTER : crushResult(from) == item ? ENTITY_CRUSHER
                                                                                                 : ENTITY_NONE;
        if (machine != ENTITY_NONE) {
            uint8_t ore = oreFor(from, machines);
            machines.push_back(machine);
            return ore;
        }
    }
    return item;
}

static bool build(const Mine &mine) {
    for (const Placed &p : mine) {
        if (!gameBuild(p.x, p.y, p.type)) {
            return false;
        }
        setEntityDirection(*getEntityAt(p.x, p.y), p.direction);
    }
    return true;
}

// The run's time in tenths, 0 if it takes more than maxTicks.
static uint32_t play(uint32_t maxTicks, uint8_t steps = 1) {
    gameStart();
    for (uint32_t t = 0; t < maxTicks && phase == Phase::Run; t += steps) {
        updateGame(steps);
    }
    return phase == Phase::Done ? gameResult().time : 0;
}

// The cheapest way for a drill on (ox, oy) to a ramp or onto a belt that already carries finished goods,
// around what stands on the map. Random extra costs of up to `noise` give other ways. Empty if there is none.
static Mine route(int ox, int oy, const std::vector<uint8_t> &machines, const bool finished[W][H], int noise) {
    struct State {
        int cost, id;
        bool operator<(const State &o) const { return cost > o.cost; }
    };
    const int STAGES = machines.size() + 1;
    // A state: something came into cell (x, y) moving `d`, with `stage` machines behind it.
    auto id = [&](int x, int y, int d, int stage) { return ((y * W + x) * 4 + d) * STAGES + stage; };
    const int N = W * H * 4 * STAGES;
    std::vector<int> dist(N, 1 << 30), from(N, -1);
    std::vector<uint8_t> type(N, 0), out(N, 0); // what was built in `from`, and the way it faces
    int extra[W][H];
    for (auto &column : extra) {
        for (int &e : column) {
            e = noise ? rng() % (noise + 1) : 0;
        }
    }
    std::priority_queue<State> queue;
    for (int d = 0; d < 4; d++) {
        int x = ox + DIR_DX[d], y = oy + DIR_DY[d];
        if (x >= 0 && x < W && y >= 0 && y < H) {
            dist[id(x, y, d, 0)] = 0;
            queue.push({0, id(x, y, d, 0)});
        }
    }
    int end = -1;
    while (!queue.empty()) {
        State s = queue.top();
        queue.pop();
        if (s.cost > dist[s.id]) {
            continue;
        }
        int stage = s.id % STAGES, d = s.id / STAGES % 4, cell = s.id / STAGES / 4, x = cell % W, y = cell / W;
        const Entity *e = getEntityAt(x, y);
        if (e) {
            bool takes = e->ioDirection & IO_IN((d + 2) % 4);
            if (stage == STAGES - 1 && takes && (e->type == ENTITY_RAMP || finished[x][y])) {
                end = s.id;
                break;
            }
            continue;
        }
        if (!isRowOwned(y) || !canPlaceEntity(getTileAt(x, y), ENTITY_CONVEYOR) || (x == ox && y == oy)) {
            continue;
        }
        auto step = [&](uint8_t what, int o, int nextStage) {
            int nx = x + DIR_DX[o], ny = y + DIR_DY[o];
            if (nx < 0 || nx >= W || ny < 0 || ny >= H) {
                return;
            }
            int next = id(nx, ny, o, nextStage), cost = s.cost + entityPrice(what) + extra[x][y];
            if (cost < dist[next]) {
                dist[next] = cost;
                from[next] = s.id;
                type[next] = what;
                out[next] = o;
                queue.push({cost, next});
            }
        };
        for (int o = 0; o < 4; o++) {
            if (o != (d + 2) % 4) {
                step(ENTITY_CONVEYOR, o, stage);
            }
        }
        if (stage < STAGES - 1) {
            step(machines[stage], d, stage + 1);
        }
    }
    Mine mine;
    if (end < 0) {
        return mine;
    }
    bool used[W][H] = {};
    int s = end;
    for (; from[s] >= 0; s = from[s]) {
        int cell = from[s] / STAGES / 4, x = cell % W, y = cell / W;
        if (used[x][y]) {
            return Mine(); // crosses itself
        }
        used[x][y] = true;
        mine.push_back({x, y, type[s], out[s]});
    }
    mine.push_back({ox, oy, ENTITY_DRILL, (uint8_t)(s / STAGES % 4)});
    return mine;
}

static void print(const Mine &mine) {
    char at[H][W][3];
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            snprintf(at[y][x], 3, "%s", getTileAt(x, y) == MAP_STONE ? "##" : " .");
        }
    }
    for (const Placed &p : mine) {
        snprintf(at[p.y][p.x], 3, "%c%c", "?bDS?CY"[p.type], "^>v<"[p.direction]);
    }
    for (int y = LOADING_BAY_ROWS; y < currentMapHeight; y++) {
        printf("    ");
        for (int x = 0; x < W; x++) {
            printf("%s ", at[y][x]);
        }
        printf("\n");
    }
}

int main(int argc, char **argv) {
    const bool verbose = argc > 1;
    const int TRIES = 400;
    const uint32_t LONG = 60 * 60 * 60; // ticks: an hour
    for (int c = 0; c < challengeCount; c++) {
        const Challenge &ch = CHALLENGES[c];
        printf("%2d %-14s %3d x %-14s 8x%d\n", c + 1, ch.name, ch.amount, itemName(ch.item), ch.rows);
        CHECK(ch.rows >= 1 && ch.rows <= H - LOADING_BAY_ROWS, "the plot does not fit the map");
        std::vector<uint8_t> machines;
        uint8_t ore = oreFor(ch.item, machines);

        gameOpen(c);
        std::vector<std::pair<int, int>> ores;
        for (int y = 0; y < currentMapHeight; y++) {
            for (int x = 0; x < W; x++) {
                if (mapTileOre(getTileAt(x, y)) == ore) {
                    ores.push_back({x, y});
                }
            }
        }

        // The cheapest mine.
        const bool none[W][H] = {};
        Mine cheap;
        int cost = 1 << 30;
        for (auto &o : ores) {
            Mine m = route(o.first, o.second, machines, none, 0);
            int sum = 0;
            for (const Placed &p : m) {
                sum += entityPrice(p.type);
            }
            if (!m.empty() && sum < cost) {
                cost = sum;
                cheap = m;
            }
        }
        CHECK(!cheap.empty(), "no ore can be brought to a ramp");
        if (cheap.empty()) {
            continue;
        }
        CHECK(build(cheap), "the cheap mine cannot be built: %s", lastToast);
        CHECK(gameCost() == cost, "the cost is $%d, not $%d", gameCost(), cost);
        records[c] = Record{};
        uint32_t slow = play(LONG);
        CHECK(slow > 0, "the cheap mine never gets there");
        CHECK(!gameBuild(0, LOADING_BAY_ROWS, ENTITY_CONVEYOR), "something was built after the run");
        gameStop();
        CHECK(gameCost() == cost, "the mine has changed by a run");
        CHECK(play(LONG, 4) == slow, "the same mine takes another time, run again and faster");

        // A fast one.
        Mine fast;
        uint32_t time = slow;
        for (int t = 0; t < TRIES; t++) {
            std::shuffle(ores.begin(), ores.end(), rng);
            Mine mine;
            uint32_t mineTime = 0;
            bool finished[W][H] = {};
            for (auto &o : ores) {
                gameOpen(c);
                build(mine);
                if (getEntityAt(o.first, o.second)) {
                    continue; // a belt lies on this ore
                }
                Mine line = route(o.first, o.second, machines, finished, t % 4 * 3);
                if (line.empty()) {
                    continue;
                }
                Mine more = mine;
                more.insert(more.end(), line.begin(), line.end());
                if (!build(line)) {
                    continue;
                }
                uint32_t its = play(mineTime ? mineTime * 6 : LONG);
                if (its && (!mineTime || its < mineTime)) {
                    mine = more;
                    mineTime = its;
                    // From the ramp back: the belts up to the last machine carry finished goods.
                    for (const Placed &p : line) {
                        if (p.type != ENTITY_CONVEYOR) {
                            break;
                        }
                        finished[p.x][p.y] = true;
                    }
                }
            }
            if (mineTime && mineTime < time) {
                time = mineTime;
                fast = mine;
            }
        }
        gameOpen(c);
        build(fast);
        int fastCost = gameCost();
        // Loaded from the save or the SD card, the machines come in another order: the time must not change.
        const uint32_t fastTime = play(LONG);
        CHECK(fastTime == time, "the fast mine takes %.1f s, built in one go", fastTime / 10.0);
        for (int i = 0; i < 20; i++) {
            Mine shuffled = fast;
            std::shuffle(shuffled.begin(), shuffled.end(), rng);
            gameOpen(c);
            build(shuffled);
            uint32_t its = play(LONG);
            CHECK(its == fastTime, "built in another order it takes %.1f s, not %.1f", its / 10.0, fastTime / 10.0);
        }
        printf("   cheap: $%d in %.1f s   fast: $%d in %.1f s   stars: $%d, %d s\n", cost, slow / 10.0, fastCost, time / 10.0,
               ch.starCost, ch.starTime);
        if (verbose) {
            print(cheap);
            printf("\n");
            print(fast);
        }
        CHECK(ch.starCost >= cost, "nothing earns the star for the cost: make it $%d or more", cost);
        CHECK(ch.starTime * 10u >= time, "nothing found earns the star for the time: make it %d s or more", (int)(time + 9) / 10);
        CHECK(ch.starTime * 10u < slow, "the cheapest mine earns the star for the time, too");
    }
    printf(failures ? "%d FAILED\n" : "All challenges OK\n", failures);
    return failures != 0;
}
