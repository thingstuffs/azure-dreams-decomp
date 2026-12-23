#ifndef DUNGEON_MENU_CALLBACK_POSITION_UPDATES_G00373_H
#define DUNGEON_MENU_CALLBACK_POSITION_UPDATES_G00373_H
/* Callback position updates shared declarations. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/menu_display.h"
#include "shared/vector.h"

struct DungeonMenuSetupBody;
typedef void (*Func)(struct DungeonMenuSetupBody *, MenuDisplayNode *);



struct DungeonMenuSetupBody;





typedef void (*FinalFunc)(void *);

/* Tables of the setup menu: the ring angle of each cursor row, then the update of node slots 1 to 7. */
typedef struct MenuSlotTables {
    s16 row_rotations[2];
    Func slot_updates[7];
} MenuSlotTables;
extern MenuSlotTables dungeon_menu_slot_callbacks;
struct MenuTableSetup;
void set_object_value_and_negation(struct MenuTableSetup *table, s32 rotation);
#include "shared/audio_commands.h"
extern UnsignedPair16 menu_cursor_target_positions[];

#include "dungeon/data.h"

/* Functions defined in this file. */
void move_value_toward_target(struct DungeonMenuSetupBody *menu, s32 unused_coord, s32 unused_y);
void slide_menu_cursor_to_index(struct DungeonMenuSetupBody *menu);
void update_state_activity_flags(struct DungeonMenuSetupBody *menu);
void update_dungeon_menu_object(struct DungeonMenuSetupBody *menu);

#endif
