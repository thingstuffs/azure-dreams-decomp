#ifndef SHARED_TOWN_STATE_H
#define SHARED_TOWN_STATE_H

#include "town/shop/item_lookup.h"

/* Record reached through the town root at +0x38. These are observed fields,
 * not a claim about the full allocation size. +0x2D5C is both threshold-tested
 * and incremented/decremented; its game meaning is not established. Unsigned
 * matches the comparisons and /100 arithmetic; signed views retain casts.
 * The list has twenty usable entries plus its zero terminator. The allocator
 * rejects indices >=20; compaction writes the terminator after twenty entries.
 * The history writer shifts twelve bytes per group; readers iterate sixteen
 * groups. Head indices wrap at the per-group limit. Allocation end unknown. */
/* The slot serializer reads bytes 0/1 as x/y indices into the grid. A slot
 * is four bytes: the allocator scales by four and the serializer copies four.
 * Only bit 7 of the last byte is identified here (set for a zero grid field). */
/* Four-byte town grid entry stored in TownStateRecord and serialized through its active-entry list.
 * The town list owner supplies the backing slots. */
typedef struct TownListEntry {
    /* 0x00 */ unsigned char gridX; /* town grid column index used to select a cell record */
    /* 0x01 */ unsigned char gridY; /* town grid row index used to select a row directory entry */
    /* 0x02 */ unsigned char unk_02;
    /* 0x03 */ unsigned char flags; /* entry flags; serialized output sets bit 7 when the selected grid field is zero */
} TownListEntry;

/* Town list and per-group history storage owned through the scene root at +0x38.
 * clear_state_history_and_head_indices clears the history regions; allocation initialization is untraced. */
typedef struct TownStateRecord {
    /* 0x0000 */ unsigned char pad_0000[0x248];
    /* 0x0248 */ TownListEntry slots[20]; /* twenty four-byte backing slots for town grid entries */
    /* 0x0298 */ unsigned char pad_0298[4];
    /* 0x029C */ void *entries[21]; /* active entry pointers; twenty entries plus a null terminator */
    /* 0x02F0 */ TownSlotSnapshot saved_monsters[20];
    /* 0x0980 */ unsigned char pad_0980[0x23DC];
    /* 0x2D5C */ unsigned int money;
    /* 0x2D60 */ int unk_2D60;
    /* 0x2D64 */ unsigned char pad_2D64[4];
    /* 0x2D68 */ unsigned int unk_2D68;
    /* 0x2D6C */ unsigned char pad_2D6C[0x41C];
    /* 0x3188 */ int unk_3188;
    /* 0x318C */ unsigned char pad_318C[0x430];
    /* 0x35BC */ short unk_35BC;
    /* 0x35BE */ short unk_35BE;
    /* 0x35C0 */ short unk_35C0;
    /* 0x35C2 */ unsigned char pad_35C2[0x46];
    /* 0x3608 */ unsigned char entry_codes[2]; /* read as two codes by set_event_flags_for_entry_codes */
    /* 0x360A */ unsigned char pad_360A[0x36];
    /* 0x3640 */ unsigned char history[16][12]; /* sixteen groups of twelve recent entry ids; newest is prepended at index 0 */
    /* 0x3700 */ unsigned char headIndices[16]; /* per-group counters incremented and wrapped at table-selected limits */
} TownStateRecord;


/* Exact access views shared across registered binary consumers. */
/* Signed output word at +8 of the town movement context. */
typedef struct TownMovementOutput {
    unsigned char pad_00[8];
    int value;
} TownMovementOutput;

/* Town scene mode and its two independently adjusted counters. */
typedef struct TownSceneModeState {
    int mode;
    int value4;
    int value8;
} TownSceneModeState;

/* Town pickups, score sprites and minigame columns index a three-word table copy. */
typedef struct TownRewardValues {
    int values[3];
} TownRewardValues;

#endif
