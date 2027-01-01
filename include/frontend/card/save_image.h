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
    /* UNION: card_boot_store_save_xor_checksum and card_boot_verify_save_xor_checksum XOR the 6014 words.
     * card_boot_load_save_and_clear_marker clears fields.dungeon_save_marker, a half of words[0], in the same image;
     * with update_entry it computes the checksum again, writes the card and restores the marker in RAM.
     * fields.dungeon_exit_pending is the other half; it is set and read through GameState. */
    union {
        s32 words[6014];
        struct {
            s16 dungeon_save_marker;
            s16 dungeon_exit_pending;
            u8 remaining[24052];
        } fields;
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
    /* The 128-byte copy into CardSaveSlot ends at +0x27F. The file ends at +0x5FFF,
     * and the devkit checksum includes four more words from the image load area. */
    u8 slot_summary_tail[116];
    u8 save_bytes_before_session_flags[7368];
    /* +0x1F48. Named by likeness only: it is written once, 3 for the first option and else 1, and no reader was found on
     * the disc. The card program of the release stores the same values at the same step in GameState.log.head.flags, which
     * lies at +0x3714. */
    u16 session_flags;
    u8 unk_1F4A[0x40C6];
} CardDevSaveWork;

/* Card I/O transfers 0x6000 bytes at the resident game state's base, extending 0x37C bytes beyond GameState. */
#define CARD_SAVE_IMAGE ((CardSaveImage *)0x80010000)
#define CARD_DEV_SAVE_WORK ((CardDevSaveWork *)0x80010000)

/* CardSaveImage uses 8 KiB allocation blocks and 128-byte transfer units. */
enum CardSaveSize {
    CARD_SAVE_BLOCKS = 3, /* Reserve this many 8 KiB blocks for each save */
    CARD_SAVE_FILE_UNITS = 0xC0, /* Transfer the whole save file in 128-byte units */
};

/* The file unit offset locates the cached CardSaveSlot within a save image. */
#define CARD_SLOT_HEADER_UNIT 4 /* Seek to the slot header at byte offset 0x200 before transferring one unit */

#endif
