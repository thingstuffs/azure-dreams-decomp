#ifndef DUNGEON_MENU_OBJECT_TABLE_INITIALIZATION_G00375_H
#define DUNGEON_MENU_OBJECT_TABLE_INITIALIZATION_G00375_H
/* Object table initialization shared declarations. */

#include "common.h"
#include "shared/menu_display.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node/registration.h"
#include "dungeon/data.h"

typedef struct MenuTableSetup {
    MenuDisplayNode *nodes; /* sixteen display nodes in one allocated body: update_dungeon_menu_object passes nodes 1 to 7 to slot_updates[0] to [6] */
    MenuDisplayBlock *blocks;
    StorageVector *vectors;
    void **record_lists;
} MenuTableSetup;

/* create_dungeon_menu_object allocates this body for the HUD cache, display motion and visibility flags. */
typedef struct DungeonMenuSetupBody {
    s32 cached_floor; /* floor number last drawn by the floor slot routine; invalidate_hud_cache stores its complement */
    s32 cached_money; /* dungeon money last drawn; invalidate_hud_cache stores the complement */
    u8 pad_08[0x8];
    s32 cached_hp; /* hit points last drawn (bar and number); invalidate_hud_cache stores the complement */
    s32 cached_max_hp; /* maximum hit points last drawn (bar and number); invalidate_hud_cache stores the complement */
    s32 turn_frames; /* rotation steps left in the display turn (the pause is not counted) */
    s32 turn_delay; /* frames to wait before the next turn step */
    s32 label_pending; /* set while the label still has to be redrawn or removed */
    s32 label_shown; /* the label replaces the hit point numbers while set */
    s32 turn_stage; /* DisplayTurnStage */
    char *label_text; /* label text: measured with strlen and passed to create_label_glyph_entries */
    s32 cached_level; /* level last drawn; invalidate_hud_cache stores the complement */
    u8 pad_34[0x4];
    s32 *cycle_index_ptr;
    MenuTableSetup tables;
    void (*final_callback)(void *); /* called by update_dungeon_menu_object after the slot callbacks when set */
    s32 display_flags;
    s32 target_display_flags;
    s32 moving;
    s32 switched_off;
} DungeonMenuSetupBody;


extern void *dungeon_menu_element_record_lists; /* first of nine command pointers */
extern MenuDisplayBlock dungeon_menu_element_blocks[9];
extern StorageVector dungeon_menu_element_vectors[9];
void invalidate_hud_cache(ObjectNodeHeader *node);
MenuDisplayNode *link_menu_nodes_and_copy_vram_block(MenuTableSetup *setup, s32 alternate_layout);


void initialize_nine_records_and_vectors(MenuTableSetup *setup);
s32 initialize_nine_record_tables(MenuTableSetup *setup, MenuDisplayNode *nodes);
void *create_dungeon_menu_object(void);

/* Bits shared by DungeonMenuSetupBody.display_flags and target_display_flags. */
enum HudDisplayFlags {
    HUD_DISPLAY_VISIBLE_BIT = 1, /* Select the displayed position unless the HUD has been switched off */
    HUD_DISPLAY_ROTATION_BIT = 2, /* Select the alternate rotation and play the slide sound when this bit changes */
    HUD_DISPLAY_ROTATED_VISIBLE = 3, /* Enable the HUD in the rotated position for the first cycle setting */
};

#endif
