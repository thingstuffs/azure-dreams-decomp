#ifndef FRONTEND_CARD_SAVE_SLOT_H
#define FRONTEND_CARD_SAVE_SLOT_H
#include "common.h"
/* Cached save header of one card slot (128-byte stride): the save image from its +0x200 on, so the marker word,
 * the stored checksum and the image's load marker lead it.  The complete table allocation bound is unestablished. */
typedef struct CardSaveSlot {
    s32 marker; /* zero for a vacant slot; set after copying a cached header */
    s32 checksum;
    s16 load_marker; /* cleared with the save image's load marker */
    u8 pad_0A[2];
    char title[0x10];
    u32 play_frames;
    u8 pad_20[4];
    s32 unk_24;
    s32 unk_28;
    s32 unk_2C;
    s32 icon_flags;
    s32 unk_34;
    u8 pad_38[0x48];
} CardSaveSlot;

/* The same header as the devkit card screens read it: they test the word at +8 whole. */
typedef struct CardDevSaveSlot {
    s32 marker; /* zero for a vacant slot; set after copying a cached header */
    u8 pad_04[4];
    s32 unk_08;
    u8 pad_0C[0x10];
    u32 play_frames;
    u8 pad_20[4];
    s32 unk_24;
    u8 pad_28[4];
    s32 unk_2C;
    s32 icon_flags;
    s32 unk_34;
    u8 pad_38[0x48];
} CardDevSaveSlot;

/* Slot title and numeric detail as the devkit screens read them through a symbol 12 bytes into each cached
 * header, with the same 128-byte stride; the full table bound is unknown. */
typedef struct CardDevSlotDetail {
    u8 title[0x20];
    s32 detail;
    u8 pad_24[0x5C];
} CardDevSlotDetail;

/* The devkit card server clears 0x280 bytes and scans five 0x80-byte headers. */
extern CardDevSaveSlot card_slot_header_cache[5];

extern CardSaveSlot card_save_slot_metadata[];

extern CardDevSlotDetail card_slot_detail_records[];

#endif
