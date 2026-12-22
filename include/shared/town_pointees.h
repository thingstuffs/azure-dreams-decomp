#ifndef SHARED_TOWN_POINTEES_H
#define SHARED_TOWN_POINTEES_H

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
    /* 0x3C */ int unk_3C;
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
    /* 0x00 */ unsigned char pad_00[0x68];
    /* 0x68 */ struct ObjectNodeHeader *scene_anchor; /* 0x80083498 = scene_object_list_anchor; readers take its position */
    /* 0x6C */ struct ItemCategory *item_categories; /* 0x80073414 = item_category_groups (0x14-byte ItemCategory
                                                       * entries; entry +0x0C points to the category's item records) */
    /* 0x70 */ struct GameWork *game_work; /* 0x80083160 = g_game_work; the blit reads its map grid */
    /* 0x74 */ struct MapRuntimeState *map_state; /* 0x8006ADBC = map_runtime_state; the Mia scene tests the map left */
} TownResourceLinks;

/* The scene root points to eight-byte progress entries. Some scenes use
 * the first word for a choice or total. Others use individual bytes
 * (TownEntryStatus) or install a callback there. Entry 34 has the
 * active flag at the same offset as an indexed state byte. */
typedef struct TownProgressEntry {
    int value;
    unsigned char state;
    unsigned char shop_value; /* entry 1: the shop entry fill_shop_slot_and_redraw shows; its position is in state */
    unsigned char event_index; /* selector modulo seven at entry 13 */
    unsigned char event_countdown;
} TownProgressEntry;

enum {
    TOWN_EVENT_CURSOR_ENTRY = 13,
    TOWN_PROGRESS_CHOICE_ENTRY = 22,
    TOWN_PROGRESS_TOTAL_ENTRY = 34
};


#endif
