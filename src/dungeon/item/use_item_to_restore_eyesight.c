#include "shared/object_node.h"
#include "dungeon/item.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/message.h"
#include "dungeon/actor/status.h"
#include "dungeon/system.h"
#include "dungeon/item/effect.h"
#include "engine/entity.h"

#include "dungeon/player/item.h"
#include "dungeon/player/state.h"
#include "dungeon/actor.h"

#include "shared/dungeon_floor.h"

/* Updates an entity and its effects, decrementing the shared counter on completion. */
s32 use_item_to_restore_eyesight(ActorRecord *actor, DungeonItemEntry *item, s16 effect_arg)
{
    void *initial_id;
    void *selected_id;

    if (actor == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)actor)->pending_item_action = item;
        begin_deferred_item_action(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }

    if ((u32)actor < KSEG1_BASE) {

        display_item_status_message(actor, item, effect_arg);
        if (feed_actor_restore_mp(actor,
                          (entity_action_selectors[actor->species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                          0) == 0) {
            place_actor_item(actor, item);
            return 1;
        }
    }

    create_timed_paired_particle_emitter(NODE_HEADER(actor)->position, 0xC02020, actor);
    if (actor->flags14 & ACTOR_PARTY_MEMBER) {
        initial_id = get_unused_text_buffer();
        selected_id = initial_id;
        if (!(actor->flags1C & ACTOR_BLIND)) {
            selected_id = expand_text_control_codes(eyesight_restored_message, initial_id);
        }
        clear_byte_and_advance(selected_id);
        display_text_with_fullwidth_adjustment(initial_id);
    }
    clear_slots_of_type(actor, STATUS_BLIND);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
