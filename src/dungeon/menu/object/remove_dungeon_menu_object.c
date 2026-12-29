#include "dungeon/menu/object_table_initialization_g00375.h"
#include "engine/resource.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/data.h"

/* Mark the display node array and menu object for removal and clear the global menu pointer. */
void remove_dungeon_menu_object(ObjectNodeHeader *object)
{
    u16 object_flags;
    s32 global_flags;
    DungeonMenuSetupBody *menu = NODE_BODY(object);
    flag_object_for_removal(menu->tables.nodes);
    dungeon_menu_object = 0;
    object_flags = object->flags;
    global_flags = object_flag_block.flags;
    object->flags = object_flags | NODE_REMOVE;
    object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
}
