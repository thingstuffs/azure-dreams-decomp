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
    void *mode;
    MenuDisplayBlock *blocks;
    DisplayPositionWords *vectors;
    s32 *record_lists;
} MenuTableSetup;

typedef struct DungeonMenuSetupBody {
    u8 pad_00[0x38];
    s32 *cycle_index_ptr;
    MenuTableSetup tables;
} DungeonMenuSetupBody;

/* extern */
extern M2C_UNK dungeon_menu_element_record_lists;
extern MenuDisplayBlock dungeon_menu_element_blocks[9];
extern DisplayPositionWords dungeon_menu_element_vectors[9];
extern void invalidate_hud_cache(void *);
extern s32 run_object_setup_and_finalize(void *, s32);
extern int dungeon_menu_tag(void *forwarded_ptr, int unused_arg, void *second_ptr);


/* Functions defined in this translation unit. */
void initialize_nine_records_and_vectors(MenuTableSetup *setup);
s32 initialize_nine_record_tables(MenuTableSetup *setup, void *mode);
void *create_dungeon_menu_object(void);

#endif
