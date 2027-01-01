#include "dungeon/actor/actor_page.h"
#include "engine/entity.h"
#include "dungeon/player.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/data.h"

/* Starts the return magic's fade and a teleport effect in the class hue for each familiar present; returns 0 without
 * the fade. */
s32 begin_return_magic_for_player_and_familiars(void) {
    s32 slot_index;
    ActorRecord *familiar;

    if (create_return_magic_ascent_effect(&scene_object_list_anchor) == NULL) {
        return 0;
    }

    for (slot_index = COLLAR_SLOT_BLUE; slot_index >= COLLAR_SLOT_RED; slot_index--) {
        familiar = dungeon_player_actor->actor.tail.player.familiars[slot_index];
        if (familiar != NULL) {
            create_orbiting_teleport_effect(familiar, teleport_hue_by_class[get_entity_class(familiar)],
                                            slot_index, TELEPORT_HOLD_ORBIT);
        }
    }

    return 1;
}
