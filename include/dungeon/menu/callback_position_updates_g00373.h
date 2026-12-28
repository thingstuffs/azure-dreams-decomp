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

/* Tables of the setup menu: the two rotation angles of the display, picked by bit 0x02 of display_flags, then the
 * update of node slots 1 to 7. */
typedef struct MenuSlotTables {
    s16 display_rotations[2];
    Func slot_updates[7];
} MenuSlotTables;
extern MenuSlotTables dungeon_menu_slot_callbacks;
struct MenuTableSetup;
void set_menu_part_rotations(struct MenuTableSetup *table, s32 rotation);
#include "shared/audio_commands.h"
extern UnsignedPair16 menu_display_target_positions[];

#include "dungeon/data.h"

void step_menu_row_rotation(struct DungeonMenuSetupBody *menu, s32 unused_coord, s32 unused_y);
void slide_hud_to_display_position(struct DungeonMenuSetupBody *menu);
void set_menu_display_flags_from_cycle_index(struct DungeonMenuSetupBody *menu);
void update_dungeon_menu_object(struct DungeonMenuSetupBody *menu);

#endif
