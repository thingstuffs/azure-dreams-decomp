#ifndef FRONTEND_CARD_SAVE_SLOT_H
#define FRONTEND_CARD_SAVE_SLOT_H
#include "common.h"
/* Cached save header of one card slot (128-byte stride): the bytes of the save file from +0x200 on, so the members
 * repeat those of GameState from there. The complete table allocation bound is unestablished. */
typedef struct CardSaveSlot {
    s32 marker; /* zero for a vacant slot; set after copying a cached header */
    s32 checksum;
    /* UNION: card_boot_load_save_and_clear_marker clears the first halfword alone, as in the save image; the devkit card
     * screens (layout_slot_window_entries, card_build_selected_slot_details) test the word whole. */
    union {
        s32 dev_dungeon_save_marker; /* nonzero when the save was made in the dungeon */
        struct {
            s16 dungeon_save_marker;
            s16 dungeon_exit_pending;
        } parts;
    } saved_mode;
    char player_name[0x10]; /* the player's name */
    u32 play_frames;
    u8 pad_20[4];
    s32 saved_money;
    s32 saved_building_total;
    s32 tower_entry_count;
    s32 icon_flags; /* saved_flag_mask: eight event flags */
    s32 dungeon_floor;
    u8 pad_38[0x48];
} CardSaveSlot;

/* The save list holds one cached CardSaveSlot per selectable file. */
#define CARD_SLOT_COUNT 5 /* Bound slot selection and cache access to the five regular saves */

/* The devkit card server clears 0x280 bytes and scans five 0x80-byte headers. */
extern CardSaveSlot card_slot_header_cache[CARD_SLOT_COUNT];

extern CardSaveSlot card_save_slot_metadata[];

/* The slot path builders reserve a suffix beyond the selectable files for temporary writes. */
#define CARD_TEMPORARY_SUFFIX 5 /* Use the temporary filename while replacing a save */

#endif
