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
/* Defer the item for the player or try feeding it; otherwise show the reset text and restore the actor's attack, defense and status slots. */
s32 use_item_to_revive_and_reset_statuses(ActorRecord *actor, DungeonItemEntry *cause, s16 amount)
{
    void *handle;
    void *msg_value;
    u8 *msg;
    void *msg_arg;
    DungeonGlobalStatus *counters;
    s32 slot;
    if (actor == dungeon_player_actor) {
        ((PlayerRecord *)actor)->pending_item_action = cause;
        begin_player_eating(actor, &view_reference_entity, &reference_tile_object, actor);
        return 0;
    }
    if ((u32)actor < KSEG1_BASE) {
        show_item_feeding_or_hit_message(actor, cause, amount);
        if (feed_actor_restore_mp(actor, (species_feed_gains[actor->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(actor, cause);
            return 1;
        }
    }
    create_timed_paired_particle_emitter(NODE_HEADER(actor)->position, 0x20C0C0, actor);

    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        handle = get_unused_text_buffer();
        msg = status_reset_lead_text;
        msg_arg = handle;
        handle = expand_text_control_codes(msg, msg_value = msg_arg);
        clear_byte_and_advance(expand_text_control_codes(status_reset_suffix_text, append_entity_display_text(actor, handle)));
        display_text_with_fullwidth_adjustment(msg_value);
    }
    if (actor->creature.state_flags & ACTOR_OUT_OF_ACTION) {
        actor->creature.hp = (actor->creature.max_hp >> 1) + 1;
    }
    actor->creature.current_attack = actor->creature.base_attack;
    actor->creature.current_defense = actor->creature.base_defense;
    for (slot = 1; slot < 0x21; slot++) {
        end_actor_status_effects(actor, slot);
    }
    actor->creature.state_flags &= ~(ACTOR_OUT_OF_ACTION | ACTOR_STATUS_MASK);
    apply_entity_effects(&actor->creature);
    clear_item_slot(cause);
    counters = &g_dungeon_status;
    counters->activity_counts.parts.pending_action_count = counters->activity_counts.parts.pending_action_count - 1;
    return 1;
}
