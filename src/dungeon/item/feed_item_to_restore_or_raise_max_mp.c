#include "shared/actor_property_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"

struct ObjectNodeHeader;
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/item/state.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/player/state.h"
#include "engine/entity.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/effect/shade.h"
#include "dungeon/system.h"
#include "shared/audio_commands.h"

/* feed_outcome selects the maximum MP bonus and the message for a party member. */
enum FeedMpResult {
    FEED_MP_PARTIAL = -1, /* Feeding left MP below maximum. Show the partial recovery message */
    FEED_MP_REFILL = 0, /* MP reach their maximum */
    FEED_MP_ALREADY_FULL = 1, /* MP was full before feeding. Try to raise the level maximum */
};

/* Feed the monster. If it accepts the food with full MP, raise its level maximum by one up to 255.
 * At the cap, a party member gets the same message as for an increase. Player use is deferred and then refused. */
s32 feed_item_to_restore_or_raise_max_mp(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    s16 feed_outcome;
    void *message_start;
    u16 selector_bits;
    u8 level_max_mp;

    feed_outcome = FEED_MP_REFILL;
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action_type);

        if (entity->creature.mp == entity->creature.max_mp) {
            feed_outcome = FEED_MP_ALREADY_FULL;
        }

        selector_bits = species_feed_gains[entity->creature.species];
        if ((s16)feed_actor_restore_mp(entity, (selector_bits >> FEED_FOOD_SHIFT) & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(entity, item);
            return 1;
        }

        if (feed_outcome != FEED_MP_REFILL) {
            level_max_mp = entity->creature.level_max_mp;
            if (level_max_mp < ACTOR_STAT_MAX) {
                entity->creature.level_max_mp = level_max_mp + 1;
                apply_entity_effects(&entity->creature);
            }
        }

        if ((entity->creature.property_flags & ACTOR_PARTY_MEMBER) != 0) {
            if (feed_outcome == FEED_MP_REFILL) {
                if (entity->creature.mp != entity->creature.max_mp) {
                    feed_outcome = FEED_MP_PARTIAL;
                }
            }

            message_start = get_unused_text_buffer();
            if (feed_outcome < FEED_MP_REFILL) {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_partial_mp_suffix_text,
                                                                 append_entity_display_text(entity, message_start)));
            } else if (feed_outcome != FEED_MP_REFILL) {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_max_mp_growth_suffix_text,
                                                                 append_entity_display_text(entity, message_start)));
            } else {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_full_mp_suffix_text,
                                                                 append_entity_display_text(entity, message_start)));
            }
            display_text_with_fullwidth_adjustment(message_start);
        }

        create_colored_effect_with_event(NODE_HEADER(entity), 0x20A0A0, AUDIO_ITEM_BENEFIT);
        clear_item_slot(item);
    } else {
        display_formatted_context_message(item_invalid_target_message);
        play_sound_if_enabled(AUDIO_REFUSED);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
