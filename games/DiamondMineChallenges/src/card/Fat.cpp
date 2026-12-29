// See Fat.h. mount(), next() and the walk through a directory are CHSd's (MIT, see NOTICE); the writing is new.
// This file runs in tests/card.cpp as well, on card images.
#pragma GCC optimize("Os", "no-ipa-sra")
#include "Fat.h"
#include "SdSpi.h"
#include <string.h>

namespace fat {

namespace {

struct Vol {
    uint32_t fat;      // LBA of the first FAT
    uint32_t fatSecs;  // sectors of one FAT
    uint32_t fats;     // how many copies of it there are
    uint32_t data;     // LBA of cluster 2
    uint32_t root;     // FAT16: LBA of the fixed root region; FAT32: root cluster
    uint32_t rootSecs; // FAT16 root region sectors; 0 means FAT32
    uint32_t info;     // FAT32: LBA of the FSInfo sector; 0 = none
    uint32_t end;      // one past the highest cluster number; 0 = not mounted
    uint32_t shift;    // log2(sectors per cluster)
};
Vol v;

const uint32_t ATTR_DIR = 0x10, ATTR_FILE = 0x20, ATTR_TEST = ATTR_DIR | 0x08 | 0x02; // folder, label, hidden
const uint32_t FREE_ENTRY = 0xE5;

uint32_t le16(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8; }
uint32_t le32(const uint8_t *p) { return le16(p) | le16(p + 2) << 16; }
inline uint16_t &u16at(uint8_t *p) { return *(uint16_t *)p; } // p 2-byte aligned
inline uint32_t &u32at(uint8_t *p) { return *(uint32_t *)p; } // p 4-byte aligned

uint32_t clusLba(uint32_t c) { return v.data + ((c - 2) << v.shift); }

// The sector of the FAT with cluster c's entry, and the entry in it.
uint32_t entrySec(uint32_t c) { return v.fat + (c >> (v.rootSecs ? 8 : 7)); }
uint32_t entryAt(uint32_t c, uint8_t *b) {
    return v.rootSecs ? u16at(b + (c << 1 & 511)) : u32at(b + (c << 2 & 511)) & 0x0FFFFFFFu;
}

// The cluster after c: 0 at the end of the chain, or an error.
int32_t next(uint32_t c, uint8_t *b) {
    if (!sd::read(entrySec(c), b)) return E_CARD;
    uint32_t n = entryAt(c, b);
    if (n >= (v.rootSecs ? 0xFFF8u : 0x0FFFFFF8u)) return 0;
    return n >= 2 && n < v.end ? (int32_t)n : (int32_t)E_CHAIN;
}

// Validates the BPB in b (the volume starts at LBA base) and fills v.
bool bpb(uint8_t *b, uint32_t base) {
    uint32_t spc = b[13], sh = 0, nf = b[16];
    while ((1u << sh) < spc) sh++;
    uint32_t rsvd = u16at(b + 14), rootSecs = (le16(b + 17) + 15) >> 4;
    uint32_t tot = le16(b + 19), fsz = u16at(b + 22);
    if (!tot) tot = u32at(b + 32);
    if (!fsz) fsz = u32at(b + 36);
    if (le16(b + 11) != 512 || (1u << sh) != spc || !rsvd || !nf || !fsz) return false;
    if (nf > 4 || fsz >= (1u << 24)) return false; // keeps nf * fsz and fsz * 256 in range
    uint32_t meta = rsvd + nf * fsz + rootSecs;
    if (meta >= tot) return false;
    uint32_t n = (tot - meta) >> sh; // clusters
    if (n < 4085) return false;      // FAT12
    // The FAT must hold an entry per cluster, and a FAT32 root must be a real cluster.
    if (fsz * (rootSecs ? 256u : 128u) < n + 2) return false;
    if (!rootSecs) {
        if (u32at(b + 44) < 2 || u32at(b + 44) >= n + 2) return false;
        if (b[40] & 0x80) return false; // only one of the FATs is in use: nobody formats like that
    }
    v.fat = base + rsvd;
    v.fatSecs = fsz;
    v.fats = nf;
    v.data = base + meta;
    v.root = rootSecs ? v.fat + nf * fsz : u32at(b + 44);
    v.rootSecs = rootSecs;
    v.info = !rootSecs && u16at(b + 48) && u16at(b + 48) < rsvd ? base + u16at(b + 48) : 0;
    v.shift = sh;
    v.end = n + 2;
    return true;
}

// Goes through a directory sector by sector.
struct Walk {
    uint32_t cluster; // the one it is in, in the end the last one; 0 = the FAT16 root region
    uint32_t sec;     // the next sector, within the cluster or the region
    uint32_t lba;     // of the sector just read
    uint32_t count;
};

// Reads the next sector into b: 1, 0 = there are no more, or an error.
int32_t step(Walk &w, uint8_t *b) {
    if (w.count++ == 4096) return E_CHAIN; // the most a directory can have: it goes round
    if (!w.cluster) {
        if (w.sec == v.rootSecs) return 0;
        w.lba = v.root + w.sec;
    } else {
        if (w.sec >> v.shift) { // this cluster is done
            int32_t n = next(w.cluster, b);
            if (n <= 0) return n;
            w.cluster = (uint32_t)n;
            w.sec = 0;
        }
        w.lba = clusLba(w.cluster) + w.sec;
    }
    w.sec++;
    return sd::read(w.lba, b) ? 1 : (int32_t)E_CARD;
}

// Finds a free cluster: E_FULL if there is none. The FSInfo of FAT32 knows about where; without it, on a big card
// that is nearly full, this can take seconds.
int32_t findFree(uint8_t *b) {
    uint32_t c = 0, cached = 0;
    if (v.info) {
        if (!sd::read(v.info, b)) return E_CARD;
        if (u32at(b + 484) == 0x61417272u) c = u32at(b + 492);
    }
    for (uint32_t left = v.end - 2; left; left--, c++) {
        if (c < 2 || c >= v.end) c = 2;
        if (entrySec(c) != cached) {
            cached = entrySec(c);
            if (!sd::read(cached, b)) return E_CARD;
        }
        if (!entryAt(c, b)) return (int32_t)c;
    }
    return E_FULL;
}

// Points cluster c at `to`, in every copy of the FAT; `was` is what must be there now.
int8_t setEntry(uint32_t c, uint32_t was, uint32_t to, uint8_t *b) {
    uint32_t sec = entrySec(c);
    if (!sd::readSure(sec, b)) return E_CARD;
    uint32_t now = entryAt(c, b);
    if (was ? now < was : now != 0) return E_CHAIN;
    if (v.rootSecs) {
        u16at(b + (c << 1 & 511)) = (uint16_t)to;
    } else {
        uint32_t &e = u32at(b + (c << 2 & 511));
        e = (e & 0xF0000000u) | (to & 0x0FFFFFFFu); // the top bits are not ours
    }
    for (uint32_t i = 0; i < v.fats; i++, sec += v.fatSecs)
        if (!sd::write(sec, b)) return E_CARD;
    return OK;
}

// Takes the free cluster c, as the end of a chain.
int8_t take(uint32_t c, uint8_t *b) {
    int8_t rc = setEntry(c, 0, 0x0FFFFFFFu, b);
    if (rc || !v.info) return rc;
    if (!sd::readSure(v.info, b)) return E_CARD;
    if (u32at(b) != 0x41615252u || u32at(b + 484) != 0x61417272u) return OK; // not an FSInfo: leave it alone
    uint32_t &count = u32at(b + 488);
    if (count && count < v.end) count--; // else not known
    u32at(b + 492) = c;
    return sd::write(v.info, b) ? OK : E_CARD;
}

// Fills cluster c with zeros, from sector `from` on.
int8_t clear(uint32_t c, uint32_t from, uint8_t *b) {
    memset(b, 0, 512);
    for (uint32_t i = from; i >> v.shift == 0; i++)
        if (!sd::write(clusLba(c) + i, b)) return E_CARD;
    return OK;
}

void fillEntry(uint8_t *e, const char *name, uint32_t attr, uint32_t cluster, uint32_t size) {
    memset(e, 0, 32);
    memcpy(e, name, 11);
    e[11] = (uint8_t)attr;
    // There is no clock: 1 January 1980, the first day there is.
    e[16] = e[18] = e[24] = 0x21;
    u16at(e + 20) = (uint16_t)(cluster >> 16);
    u16at(e + 26) = (uint16_t)cluster;
    u32at(e + 28) = size;
}

// A new file with a block of data, or a new folder (data == nullptr): its cluster, or an error.
int32_t make(uint32_t dir, const char *name, const uint8_t *data, uint32_t size, uint8_t *b) {
    // Where its entry goes: the first free one, or a new cluster at the end of the directory.
    Walk w = {dir, 0, 0, 0};
    uint32_t at = 512;
    while (at == 512) {
        int32_t rc = step(w, b);
        if (rc < 0) return rc;
        if (rc) {
            for (at = 0; at < 512 && b[at] && b[at] != FREE_ENTRY;) at += 32;
            continue;
        }
        if (!w.cluster) return E_FULL; // the root directory of FAT16 cannot grow
        int32_t c = findFree(b);
        if (c < 0) return c;
        if ((rc = clear((uint32_t)c, 0, b)) || (rc = take((uint32_t)c, b))) return rc;
        if ((rc = setEntry(w.cluster, v.rootSecs ? 0xFFF8u : 0x0FFFFFF8u, (uint32_t)c, b))) return rc;
        w.lba = clusLba((uint32_t)c);
        at = 0;
    }

    int32_t c = findFree(b), rc;
    if (c < 0) return c;
    if (!data) {
        memset(b, 0, 512);
        fillEntry(b, ".          ", ATTR_DIR, (uint32_t)c, 0);
        fillEntry(b + 32, "..         ", ATTR_DIR, 0, 0); // the root is 0 here, also on FAT32
    }
    if (!sd::write(clusLba((uint32_t)c), data ? data : b)) return E_CARD;
    if (!data && (rc = clear((uint32_t)c, 1, b))) return rc;
    if ((rc = take((uint32_t)c, b))) return rc;

    if (!sd::readSure(w.lba, b)) return E_CARD;
    if (b[at] && b[at] != FREE_ENTRY) return E_CHAIN;
    if (!b[at] && at < 480) b[at + 32] = 0; // it was the end of the directory: that is one further now
    fillEntry(b + at, name, data ? ATTR_FILE : ATTR_DIR, (uint32_t)c, size);
    return sd::write(w.lba, b) ? c : (int32_t)E_CARD;
}

} // namespace

int8_t mount(uint8_t *b) {
    v.end = 0;
    uint32_t base = 0;
    for (uint32_t pass = 0;; pass++) {
        if (!sd::read(base, b)) return E_CARD;
        if (u16at(b + 510) != 0xAA55) return E_NOFS;
        if ((b[0] == 0xEB || b[0] == 0xE9) && bpb(b, base)) return OK;
        if (pass) return E_NOFS;
        // LBA 0 is not a usable boot sector: read it as an MBR and take the first FAT partition.
        for (const uint8_t *p = b + 446; p < b + 510; p += 16) {
            uint32_t t = p[4];
            if (t < 16 && (0x5852u >> t & 1)) { // 01 04 06 0B 0C 0E
                base = le32(p + 8);
                break;
            }
        }
        if (!base) return E_NOFS;
    }
}

int8_t folder(const char *name, File &dir, uint8_t *b) {
    if (!v.end) return E_NOTFOUND;
    Walk w = {v.rootSecs ? 0 : v.root, 0, 0, 0};
    int32_t rc;
    while ((rc = step(w, b)) > 0) {
        for (uint8_t *e = b; e < b + 512; e += 32) {
            if (!e[0]) return E_NOTFOUND; // end-of-directory mark
            if (e[0] == FREE_ENTRY || (e[11] & ATTR_TEST) != ATTR_DIR || memcmp(e, name, 11)) continue;
            dir.cluster = u16at(e + 26) | (v.rootSecs ? 0u : (uint32_t)u16at(e + 20) << 16);
            dir.size = 0;
            return dir.cluster >= 2 && dir.cluster < v.end ? OK : E_CHAIN;
        }
    }
    return rc ? (int8_t)rc : (int8_t)E_NOTFOUND;
}

int8_t folderOrNew(const char *name, File &dir, uint8_t *b) {
    int8_t rc = folder(name, dir, b);
    if (rc != E_NOTFOUND || !v.end) return rc;
    int32_t c = make(v.rootSecs ? 0 : v.root, name, nullptr, 0, b);
    if (c < 0) return (int8_t)c;
    dir.cluster = (uint32_t)c;
    dir.size = 0;
    return OK;
}

int8_t list(const File &dir, ListFn fn, void *ctx, uint8_t *b) {
    Walk w = {dir.cluster, 0, 0, 0};
    int32_t rc;
    while ((rc = step(w, b)) > 0) {
        for (uint8_t *e = b; e < b + 512; e += 32) {
            if (!e[0]) return OK;
            if (e[0] == FREE_ENTRY || (e[11] & ATTR_TEST)) continue;
            File f;
            f.cluster = u16at(e + 26) | (v.rootSecs ? 0u : (uint32_t)u16at(e + 20) << 16);
            f.size = u32at(e + 28);
            fn((const char *)e, f, ctx);
        }
    }
    return (int8_t)rc;
}

int8_t read(const File &f, uint8_t *b) {
    if (f.cluster < 2 || f.cluster >= v.end) return E_CHAIN;
    return sd::read(clusLba(f.cluster), b) ? OK : E_CARD;
}

int8_t create(const File &dir, const char *name, const uint8_t *data, uint32_t size, uint8_t *b) {
    int32_t c = make(dir.cluster, name, data, size, b);
    return c < 0 ? (int8_t)c : (int8_t)OK;
}

} // namespace fat
