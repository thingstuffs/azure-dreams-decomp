#include "shared/object_node.h"
#include "dungeon/item.h"
#include "shared/entity_action_selectors.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/effect.h"
#include "dungeon/item/message.h"
#include "engine/entity.h"
#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/player/state.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
/* Defer the item for the player; a refused feed drops it. Otherwise revive the actor if out of action, restore
 * attack and defense and clear statuses. */
s32 use_item_to_revive_and_reset_statuses(ActorRecord *actor, DungeonItemEntry *item, s16 action_type) {
    u8 *text_cursor;
    void *message_start;
    u8 *msg;
    u8 *buffer;
    DungeonGlobalStatus *counters;
    s32 status_type;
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
    create_timed_paired_particle_emitter(NODE_HEADER(actor)->position, 0x20C0C0, actor);

    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        text_cursor = get_unused_text_buffer();
        msg = status_reset_lead_text;
        buffer = text_cursor;
        text_cursor = expand_text_control_codes(msg, message_start = buffer);
        clear_byte_and_advance(
            expand_text_control_codes(status_reset_suffix_text, append_entity_display_text(actor, text_cursor)));
        display_text_with_fullwidth_adjustment(message_start);
    }
    if (actor->creature.state_flags & ACTOR_OUT_OF_ACTION) {
        actor->creature.hp = (actor->creature.max_hp >> 1) + 1;
    }
    actor->creature.current_attack = actor->creature.base_attack;
    actor->creature.current_defense = actor->creature.base_defense;
    for (status_type = 1; status_type < 0x21; status_type++) {
        end_actor_status_effects(actor, status_type);
    }
    actor->creature.state_flags &= ~(ACTOR_OUT_OF_ACTION | ACTOR_STATUS_MASK);
    apply_entity_effects(&actor->creature);
    clear_item_slot(item);
    counters = &g_dungeon_status;
    counters->activity_counts.parts.pending_action_count--;
    return 1;
}
