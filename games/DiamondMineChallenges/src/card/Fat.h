#pragma once
#include <stdint.h>

// Small files on a FAT16 or FAT32 card. From CHSd (MIT, see NOTICE), with making files and folders added.
//
// Nothing that is on the card is ever changed or deleted. A file is at most one block long. What is new is written
// first and gets its name last, so a card pulled out half way loses nothing but, at worst, a few free clusters.
//
// Every call borrows `buf`, 512 bytes at a multiple of 4. Names are 8.3 as a directory keeps them: 11 characters,
// capitals, padded with spaces ("WORDS   DIC"). The rules of SdSpi.h hold here, too.
namespace fat {

enum Err : int8_t {
    OK = 0,
    E_CARD = -1,     // the card did not deliver or take a block
    E_NOFS = -2,     // no FAT16 or FAT32 on it, exFAT included
    E_NOTFOUND = -3,
    E_CHAIN = -4,    // the card's file system is damaged
    E_FULL = -5,
};

struct File {
    uint32_t cluster; // its first; 0 = the fixed root directory of FAT16, or an empty file
    uint32_t size;    // bytes; 0 for a folder
};

// Finds the file system, after sd::init(). Everything below needs it.
int8_t mount(uint8_t *buf);

// A folder in the root directory; the second one makes it if there is none.
int8_t folder(const char *name, File &dir, uint8_t *buf);
int8_t folderOrNew(const char *name, File &dir, uint8_t *buf);

// Hands every file in `dir` to fn, in the order of the directory. fn must not touch buf nor the card.
typedef void (*ListFn)(const char *name, const File &f, void *ctx);
int8_t list(const File &dir, ListFn fn, void *ctx, uint8_t *buf);

// The first block of a file, into buf.
int8_t read(const File &f, uint8_t *buf);

// A new file of `size` bytes, 1..512; `data` is 512 bytes whatever the size, and not in buf. The caller has made
// sure that there is no file of this name.
int8_t create(const File &dir, const char *name, const uint8_t *data, uint32_t size, uint8_t *buf);

} // namespace fat
