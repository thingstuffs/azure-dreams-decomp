#ifndef SHARED_TOWN_POINTEES_H
#define SHARED_TOWN_POINTEES_H

/* Observed TOWN root pointees. Sizes below describe accessed layout only;
 * allocation ends and identities of nested pointers remain unproved.
 * Position +04/+08 are advanced by +10/+14 in the movement update; setters,
 * range tests and tile-to-world scaling independently use the same words.
 * +10/+14 also receive position copies, so no universal velocity name is used. */
/* Position/auxiliary state owned through the town root at +0x1C.
 * Scene coordinate setters write x/y; the allocation initializer remains unproven. */
typedef struct TownPositionState {
    /* 0x00 */ int script_var_0;
    /* 0x04 */ int x; /* town X position; tile-based setters scale coordinates by 64 before adding offsets */
    /* 0x08 */ int y; /* town Y position; tile-based setters scale coordinates by 64 before adding offsets */
    /* 0x0C */ unsigned char pad_0C[4];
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

/* Resource/table graph reached through the town scene root at +0x24: initialize_town_resource_context publishes
 * the static town_resource_links table there (src/town/menu/window.c).  The members below are typed from that
 * table's words in TOWN_TOWN.BIN (foff 0x568BC, vma 0x800D401C). */
typedef struct TownResourceLinks {
    /* 0x00 */ unsigned char pad_00[0x68];
    /* 0x68 */ struct ObjectNodeHeader *scene_anchor; /* 0x80083498 = scene_object_list_anchor; readers take its position */
    /* 0x6C */ struct ItemCategory *item_categories; /* 0x80073414 = item_category_groups (0x14-byte ItemCategory
                                                       * entries; entry +0x0C points to the category's item records) */
    /* 0x70 */ struct GameWork *game_work; /* 0x80083160 = g_game_work; the blit reads its map grid */
} TownResourceLinks;

/* Root +40 has indexed eight-byte views as well as these fixed fields.
 * No extent for that indexed region is asserted here. */
/* Event cursor within the town root progress state, updated by scene event callbacks.
 * The seven-entry event selector wraps eventIndex; the adjacent counter controls countdown dispatch. */
typedef struct TownEventCursor {
    /* 0x00 */ unsigned char pad_00[6];
    /* 0x06 */ unsigned char eventIndex; /* event table index, incremented modulo 7 */
    /* 0x07 */ unsigned char counter; /* scene countdown byte; decremented and dispatched when it reaches zero */
} TownEventCursor;

/* Town event/progress context reached through the scene root at +0x40.
 * Event callbacks update its embedded cursor; the remaining fields have callback-specific uses. */
typedef struct TownProgressState {
    /* 0x000 */ unsigned char pad_000[0x68];
    /* 0x068 */ TownEventCursor eventCursor; /* seven-entry event selector and countdown byte */
    /* 0x070 */ unsigned char pad_070[0x40];
    /* 0x0B0 */ int unk_B0;
    /* 0x0B4 */ unsigned char pad_0B4[0x5C];
    /* 0x110 */ int running_total;
    /* 0x114 */ signed char active_flag;
    /* 0x115 */ unsigned char pad_115[3];
} TownProgressState;

/* Exact access views shared across registered binary consumers. */
/* Town resource group selector at +0xA, separate from signed motion height. */
typedef struct TownResourceGroupView {
    unsigned char pad_00[0xA];
    short unk_0A;
} TownResourceGroupView;

#endif
