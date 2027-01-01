/* Icons that stand for an item or for an actor's state: tables of the icon words and the priority of the state flags. */
#include "common.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "slus.h"
#include "shared/monster_ids.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_property_flags.h"

/* Indexes display_icon_commands through patterned_icon_indices. */
SpritePartCommand *get_patterned_display_icon(s32 index) {
    return display_icon_commands[patterned_icon_indices[index]];
}

/* Indexes display_icon_commands through unpatterned_icon_indices. */
SpritePartCommand *get_unpatterned_display_icon(s32 index) {
    return display_icon_commands[unpatterned_icon_indices[index]];
}

/* Map the first set low flag bit to priority 0, 1, or 2, defaulting to 3. */
int get_low_flag_priority(int flags) {
    int priority = 3;

    if (flags & ACTOR_ELEMENT_FIRE) {
        priority = 0;
    } else if (flags & ACTOR_ELEMENT_WATER) {
        priority = 1;
    } else if (flags & ACTOR_ELEMENT_WIND) {
        priority = 2;
    }

    return priority;
}

/* Return the first element bit set in the actor's flags14 (0 to 2), or 3 for the player (species 0) or when none is
 * set. */
s32 get_actor_element_priority(ActorRecord *actor) {
    int priority = 3;

    if (actor->creature.species != MONSTER_PLAYER) {
        priority = get_low_flag_priority(actor->creature.property_flags);
    }

    return priority;
}

/* Returns the status code of the highest slot 1 to 11 whose effect the actor has, else slot 0; for effect 7 above 0,
 * the slot before. */
s32 select_mapped_object_status_code(struct ActorRecord *actor) {
    s32 query_index;
    u8 query_id;

    for (query_index = 0xB; query_index > 0; query_index--) {
        if (get_entity_effect_value(&actor->creature, status_code_query_effect_ids[query_index]) != 0) {
            break;
        }
    }

    query_id = status_code_query_effect_ids[query_index];
    if ((query_id == STATUS_SPEED) && (get_entity_effect_value(&actor->creature, (s8)query_id) > 0)) {
        query_index--;
    }

    return mapped_object_status_codes[query_index];
}
