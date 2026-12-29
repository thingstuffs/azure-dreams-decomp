#ifndef SHARED_TOWN_POINTEES_H
#define SHARED_TOWN_POINTEES_H

#include "shared/town_event_state.h"

/* Observed TOWN root pointees. Sizes below describe accessed layout only;
 * allocation ends and identities of nested pointers remain unproved.
 * Position +04/+08 are advanced by +10/+14 in the movement update; setters,
 * range tests and tile-to-world scaling independently use the same words.
 * +10/+14 also receive position copies, so no universal velocity name is used. */
/* Position/auxiliary state owned through the town root at +0x1C.
 * Scene coordinate setters write x/y; the allocation initializer remains unproven. */
/* The resource context publishes the script controller's sixteen variables and the default script after them here. */
typedef struct TownPositionState {
    /* 0x00 */ int script_var_0;
    /* 0x04 */ int x; /* town X position; tile-based setters scale coordinates by 64 before adding offsets */
    /* 0x08 */ int y; /* town Y position; tile-based setters scale coordinates by 64 before adding offsets */
    /* 0x0C */ int script_var_3;
    /* 0x10 */ int script_var_4; /* auxiliary X word; movement adds it to x, other callbacks store position copies */
    /* 0x14 */ int script_var_5; /* auxiliary Y word; movement adds it to y, other callbacks store position copies */
    /* 0x18 */ int script_var_6;
    /* 0x1C */ int script_var_7;
    /* 0x20 */ unsigned char pad_20[0x14];
    /* 0x34 */ int row_index;
    /* 0x38 */ int script_var_14;
    /* 0x3C */ int script_var_15;
    /* 0x40 */ void *default_script;
} TownPositionState;

struct ObjectNodeHeader;
struct ItemCategory;
struct GameWork;
struct MapRuntimeState;

/* Resource and table graph reached through the town scene root at +0x24: initialize_town_resource_context
 * publishes the static town_resource_links table there (src/town/menu/window.c). The members below are typed
 * from the words of that table. */
typedef struct TownResourceLinks {
    /* 0x00 */ int *shared_words[21]; /* the 21 words that stand before the resource context, one address each in order; no
                                       * routine is known that reads them through this table */
    /* 0x54 */ unsigned int *town_money; /* 0x80012D5C = GameState.town_money */
    /* 0x58 */ unsigned int *deepest_floor; /* 0x80012D60 = GameState.deepest_floor */
    /* 0x5C */ void *empty[2]; /* zero in the table */
    /* 0x64 */ unsigned int *event_flags; /* 0x80012D70 = GameState.event_flags */
    /* 0x68 */ struct ObjectNodeHeader *scene_anchor; /* 0x80083498 = scene_object_list_anchor; readers take its position */
    /* 0x6C */ struct ItemCategory *item_categories; /* 0x80073414 = item_category_groups (0x14-byte ItemCategory
                                                       * entries; entry +0x0C points to the category's item records) */
    /* 0x70 */ struct GameWork *game_work; /* 0x80083160 = g_game_work; the blit reads its map grid */
    /* 0x74 */ struct MapRuntimeState *map_state; /* 0x8006ADBC = map_runtime_state; the Mia scene tests the map left */
} TownResourceLinks;

/* The saved game keeps one eight-byte progress entry per town scene, by scene entry index; entries 13, 22 and 34 are also read by their number from other scenes. */
typedef struct TownProgressRecord {
    int value; /* a choice, a total or a charge */
    unsigned char state;
    unsigned char shop_value; /* entry 1: the shop entry fill_shop_slot_and_set_choice_flag shows; its position is in state */
    unsigned char event_index; /* selector modulo seven at entry 13 */
    unsigned char event_countdown;
} TownProgressRecord;

/* The library and theater scenes count in single bytes. */
typedef struct TownEntryStatus {
    unsigned char ready_count; /* Library answers counted for the entry; at two the entry is consumed and cleared. */
    unsigned char countdown; /* theater countdown; in the library the index of the response */
    unsigned char counter; /* Library action sets two and clears its script flag at zero. */
    unsigned char pad_03[5];
} TownEntryStatus;

/* UNION: the town scene that is loaded, and the entry it takes, decide the layout. Most scenes use the entry that entry_index
 * names: the opening scenes keep next_step there, the pool scene pending_script, the home bath toggle, and the library,
 * theater, restaurant and Nico's house count in status or progress. Entry 1 has two layouts: event in the player's home
 * (town_event_state points to it) and progress in the unloaded home (scene_progress_event_entry). The entries
 * TOWN_EVENT_CURSOR_ENTRY, TOWN_PROGRESS_CHOICE_ENTRY and TOWN_PROGRESS_TOTAL_ENTRY are taken by their number and hold
 * progress; so the pool scene uses two entries. */
typedef union TownProgressEntry {
    TownProgressRecord progress;
    TownEntryStatus status;
    TownEventState event; /* entry 1 while the home event script runs: town_event_state points to it */
    unsigned char toggle; /* home bath: which of its two default scripts comes next */
    void (*next_step)(void); /* birth scene: the step the next visit starts with */
    unsigned char *pending_script; /* pool scene: the place in its script where the next visit goes on, 0 if none */
} TownProgressEntry;

enum {
    TOWN_EVENT_CURSOR_ENTRY = 13,
    TOWN_PROGRESS_CHOICE_ENTRY = 22,
    TOWN_PROGRESS_TOTAL_ENTRY = 34
};


#endif
