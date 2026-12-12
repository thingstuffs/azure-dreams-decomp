#include "dungeon/actor/actor_page.h"
#include "dungeon/player.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/data.h"

extern s32 get_entity_class(void *);

/* Update the two occupied object slots using their table heights when enabled. */
s32 begin_return_magic_for_player_and_familiars(void)
{
    s32 slot_index;
    ActorRecord *object;
    DungeonActorPage *object_page;
    s16 *height_table;

    if (create_linked_actor_fade_effect(&scene_object_list_anchor) == 0) {
        return 0;
    }

    slot_index = 1;
    object_page = (DungeonActorPage *)0x800E0000;
    height_table = actor_event_values;
    do {
        object = ((FamiliarItemSlotView *)((u8 *)object_page->player + slot_index * 4))->familiar;
        if (object != 0) {
            create_orbiting_teleport_effect(object, height_table[get_entity_class(object)],
                          (s16)slot_index, 0);
        }
        slot_index--;
    } while (slot_index >= 0);

    return 1;
}
