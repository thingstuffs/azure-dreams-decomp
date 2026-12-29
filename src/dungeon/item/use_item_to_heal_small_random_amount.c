#include "shared/object_node.h"
#include "dungeon/item.h"
#include "shared/actor_property_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "engine/town.h"


#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/item/message.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/item/effect.h"


#include "shared/dungeon_floor.h"


/* Uses a healing item: queues 7 to 10 HP up to what is missing, with a message for party members. The player's use is
 * deferred. */
s32 use_item_to_heal_small_random_amount(ActorRecord *target, DungeonItemEntry *item, s16 action_type) {
    s16 stat_gap;
    s16 feed_result;
    s32 stat_gain;
    void *effect_text;

    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target)) {
        show_item_feeding_or_hit_message(target, item, action_type);
        feed_result = feed_actor_restore_mp(target,
                          (species_feed_gains[target->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                          item);
        if (feed_result == 0) {
            place_actor_item(target, item);
            return 1;
        }
    }

    stat_gain = (generate_random_value() & 3) + 7;
    if (stat_gain >= ACTOR_STAT_LIMIT) {
        stat_gain = ACTOR_STAT_MAX;
    }

    stat_gap = target->creature.max_hp - target->creature.hp;
    if (stat_gap < stat_gain) {
        stat_gain = stat_gap;
    }
    target->creature.hp_delta = stat_gain;

    if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
        void *message_target;
        void *message_start;

        effect_text = get_unused_text_buffer();

        message_target = target;
        message_start = effect_text;
        effect_text = append_entity_display_text(message_target, message_start);
        clear_byte_and_advance(expand_text_control_codes(
            small_heal_period,
            format_fullwidth_decimal(target->creature.hp_delta,
                          expand_text_control_codes(small_heal_recovery_lead_text, effect_text))));
        display_text_with_fullwidth_adjustment(message_start);
    }

    create_timed_paired_particle_emitter(NODE_HEADER(target)->position, 0x20E020, target);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
