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

/* Uses a blindness curing item. The player's use is deferred (returns 0); a refused item is dropped. */
s32 use_item_to_restore_eyesight(ActorRecord *actor, DungeonItemEntry *item, s16 action_type) {
    void *message_start;
    u8 *text_end;

    if (actor == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(actor)) {

        show_item_feeding_or_hit_message(actor, item, action_type);
        if (feed_actor_restore_mp(actor,
                                  (species_feed_gains[actor->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                                  NULL) == 0) {
            place_actor_item(actor, item);
            return 1;
        }
    }

    create_timed_paired_particle_emitter(NODE_HEADER(actor)->position, 0xC02020, actor);
    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        message_start = get_unused_text_buffer();
        text_end = message_start;
        if (!(actor->creature.state_flags & ACTOR_BLIND)) {
            text_end = expand_text_control_codes(eyesight_restored_message, message_start);
        }
        clear_byte_and_advance(text_end);
        display_text_with_fullwidth_adjustment(message_start);
    }
    end_actor_status_effects(actor, STATUS_BLIND);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
