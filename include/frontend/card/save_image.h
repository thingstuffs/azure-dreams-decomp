#ifndef FRONTEND_CARD_SAVE_IMAGE_H
#define FRONTEND_CARD_SAVE_IMAGE_H
#include "common.h"
/* The first four bytes of a file on a PlayStation memory card. */
typedef struct CardSaveHeaderPrefix {
    char magic[2]; /* "SC" */
    u8 icon_type; /* 0x11 to 0x13: the number of icon frames in the low bits */
    u8 block_count;
} CardSaveHeaderPrefix;

typedef struct CardSaveIconPalette {
    u8 bytes[0x20];
} CardSaveIconPalette;

/* 0xC0 file units of 128 bytes. The checksum covers 6014 words after
 * +0x208; the load path also clears the signed halfword at that offset. */
typedef struct CardSaveImage {
    CardSaveHeaderPrefix prefix;
    char title_and_reserved[0x5C]; /* description starts at +4; palette starts at +0x60 */
    CardSaveIconPalette icon_clut;
    u32 icon_frames[3][0x20]; /* three 16 x 16 frames of 4-bit pixels */
    /* The slot header of the save list starts here and runs on over the checksum and the first data words. */
    u8 slot_header[4];
    s32 checksum;
    /* UNION: card_boot_load_save_and_clear_marker saves and clears the leading halfword of its save image
     * (fields.load_marker) and passes the same image to card_boot_store_save_xor_checksum, which XORs the
     * 6014 data words (words) starting with the word that holds that halfword; the marker is put back after
     * the write. A halfword store into the first checksum word has no plain spelling. */
    union {
        s32 words[6014];
        struct { s16 load_marker; u8 remaining[0x5DF6]; } fields;
    } data;
} CardSaveImage;
/* The developer checksum reads four more words than the shipping card file. */
typedef struct CardDevSaveWork {
    struct {
        CardSaveHeaderPrefix prefix;
        char title_and_reserved[0x1FC];
    } header;
    u8 slot_header[4]; /* the marker word of the slot's 128-byte header (CardSaveSlot), which runs on from here */
    s32 checksum; /* over the record from the next member on */
    s32 dungeon_save_marker; /* 1 for a save made in the dungeon; the card program of the release keeps two halfwords here (GameState) */
    /* PAD: Bytes 0x20C-0x1F47 and 0x1F4A-0x600F are saved game state that the card screens do not take apart. They move
     * only as a whole: the file holds the bytes to 0x5FFF, the checksum reads all of them as words, and 0x200-0x27F go to
     * the slot header cache as a CardSaveSlot. */
    u8 unk_020C[0x1D3C];
    /* +0x1F48. Named by likeness only: it is written once, 3 for the first option and else 1, and no reader was found on
     * the disc. The card program of the release stores the same values at the same step in GameState.log.head.flags, which
     * lies at +0x3714. */
    u16 session_flags;
    u8 unk_1F4A[0x40C6];
} CardDevSaveWork;

/* A save file is the first part of the resident game state (shared/game_state.h): the card screens load it there and
 * write it from there. */
#define CARD_SAVE_IMAGE ((CardSaveImage *)0x80010000)
#define CARD_DEV_SAVE_WORK ((CardDevSaveWork *)0x80010000)
#endif
