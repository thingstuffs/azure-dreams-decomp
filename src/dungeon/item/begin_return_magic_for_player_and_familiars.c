#include "dungeon/actor/actor_page.h"
#include "engine/entity.h"
#include "dungeon/player.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/data.h"


/* Update the two occupied object slots using their table heights when enabled. */
s32 begin_return_magic_for_player_and_familiars(void)
{
    s32 slot_index;
    ActorRecord *object;

    if (create_linked_actor_fade_effect(&scene_object_list_anchor) == 0) {
        return 0;
    }

    for (slot_index = 1; slot_index >= 0; slot_index--) {
        object = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
        if (object != 0) {
            create_orbiting_teleport_effect(object, actor_event_values[get_entity_class(object)],
                          (s16)slot_index, 0);
        }
    }

    return 1;
}
