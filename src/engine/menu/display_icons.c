/* Icons that stand for an item or for an actor's state: tables of the icon words and the priority of the state flags. */
#include "common.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "slus.h"

/* Indexes display_icon_commands through patterned_icon_indices. */
SpritePartCommand *lookup_patterned_display_icon(s32 index) {
    return display_icon_commands[patterned_icon_indices[index]];
}

/* Indexes display_icon_commands through unpatterned_icon_indices. */
SpritePartCommand *lookup_unpatterned_display_icon(s32 index) {
    return display_icon_commands[unpatterned_icon_indices[index]];
}

/* Map the first set low flag bit to priority 0, 1, or 2, defaulting to 3. */
int get_low_flag_priority(int flags) {
    int priority = 3;

    if (flags & 1) {
        priority = 0;
    } else if (flags & 2) {
        priority = 1;
    } else if (flags & 4) {
        priority = 2;
    }

    return priority;
}

/* Return the record's flag priority, or 3 when its enabling byte is clear. */
s32 get_actor_element_priority(ActorRecord *actor)
{
    int priority = 3;

    if (actor->creature.species != 0) {
        priority = get_low_flag_priority(actor->creature.property_flags);
    }

    return priority;
}

/* Selects a table value from descending object queries, with an adjustment for query 7. */
s32 select_mapped_object_status_code(struct ActorRecord *actor) {
    s32 query_index;
    u8 query_id;

    for (query_index = 0xB; query_index > 0; query_index--) {
        if (get_entity_effect_value(&actor->creature, status_code_query_effect_ids[query_index]) != 0) {
            break;
        }
    }

    query_id = status_code_query_effect_ids[query_index];
    if ((query_id == 7) && (get_entity_effect_value(&actor->creature, (s8) query_id) > 0)) {
        query_index--;
    }

    return mapped_object_status_codes[query_index];
}
