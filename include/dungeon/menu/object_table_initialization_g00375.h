#ifndef DUNGEON_MENU_OBJECT_TABLE_INITIALIZATION_G00375_H
#define DUNGEON_MENU_OBJECT_TABLE_INITIALIZATION_G00375_H
/* Object table initialization shared declarations. */

#include "common.h"
#include "shared/menu_display.h"
#include "m2c_compat.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node/registration.h"
#include "dungeon/data.h"

typedef struct MenuTableSetup {
    MenuDisplayNode *nodes; /* sixteen display nodes in one allocated body: update_dungeon_menu_object passes node i to slot callback i */
    MenuDisplayBlock *blocks;
    DisplayPositionWords *vectors;
    void **record_lists;
} MenuTableSetup;

/* Body of the dungeon menu node create_dungeon_menu_object allocates (dungeon_menu_object); invalidate_hud_cache,
 * the cursor slide and the activity flag update read it. */
typedef struct DungeonMenuSetupBody {
    s32 cached_floor; /* floor number last drawn by the floor slot routine; invalidate_hud_cache stores its complement */
    s32 cached_money; /* dungeon money last drawn; invalidate_hud_cache stores the complement */
    u8 pad_08[0x8];
    s32 cached_hp; /* hit points last drawn (bar and number); invalidate_hud_cache stores the complement */
    s32 cached_max_hp; /* maximum hit points last drawn (bar and number); invalidate_hud_cache stores the complement */
    s32 turn_frames; /* frames left in the display turn */
    s32 turn_delay; /* frames to wait before the next turn step */
    s32 label_pending; /* the label is redrawn or removed on the next update */
    s32 label_shown; /* the label replaces the hit point numbers while set */
    s32 turn_stage; /* DisplayTurnStage */
    char *label_text; /* label text: measured with strlen and passed to create_label_glyph_entries */
    s32 cached_level; /* level last drawn; invalidate_hud_cache stores the complement */
    u8 pad_34[0x4];
    s32 *cycle_index_ptr;
    MenuTableSetup tables;
    void (*final_callback)(void *); /* called by update_dungeon_menu_object after the slot callbacks when set */
    s32 unk_50;
    s32 unk_54;
    s32 unk_58;
    s32 unk_5C;
} DungeonMenuSetupBody;

/* extern */
extern void *dungeon_menu_element_record_lists; /* first of nine command pointers */
extern MenuDisplayBlock dungeon_menu_element_blocks[9];
extern DisplayPositionWords dungeon_menu_element_vectors[9];
void invalidate_hud_cache(ObjectNodeHeader *node);
MenuDisplayNode *run_object_setup_and_finalize(MenuTableSetup *setup, s32 context);
extern int dungeon_menu_tag(void *forwarded_ptr, int unused_arg, void *second_ptr);


/* Functions defined in this translation unit. */
void initialize_nine_records_and_vectors(MenuTableSetup *setup);
s32 initialize_nine_record_tables(MenuTableSetup *setup, MenuDisplayNode *nodes);
void *create_dungeon_menu_object(void);

#endif
