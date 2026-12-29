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

/* Uses an MP food: restores MP and, if MP was already full, raises the level's maximum MP by 1. The player's use is
 * deferred. */
s32 feed_item_to_restore_or_raise_max_mp(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    s16 feed_outcome;
    void *message_start;
    u16 type_flags;
    u8 level_max_mp;

    feed_outcome = 0;
    if (entity == dungeon_player_actor) {
        ((PlayerRecord *)entity)->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action_type);

        if (entity->creature.mp == entity->creature.max_mp) {
            feed_outcome = 1;
        }

        type_flags = species_feed_gains[entity->creature.species];
        if ((s16)feed_actor_restore_mp(entity, (type_flags >> FEED_FOOD_SHIFT) & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(entity, item);
            return 1;
        }

        if (feed_outcome != 0) {
            level_max_mp = entity->creature.level_max_mp;
            if (level_max_mp < 0xFF) {
                entity->creature.level_max_mp = level_max_mp + 1;
                apply_entity_effects(&entity->creature);
            }
        }

        if ((entity->creature.property_flags & ACTOR_PARTY_MEMBER) != 0) {
            if (feed_outcome == 0) {
                if (entity->creature.mp != entity->creature.max_mp) {
                    feed_outcome = -1;
                }
            }

            message_start = get_unused_text_buffer();
            if (feed_outcome < 0) {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_partial_mp_suffix_text,
                                            append_entity_display_text(entity, message_start)));
            } else if (feed_outcome != 0) {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_max_mp_growth_suffix_text,
                                            append_entity_display_text(entity, message_start)));
            } else {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_full_mp_suffix_text,
                                            append_entity_display_text(entity, message_start)));
            }
            display_text_with_fullwidth_adjustment(message_start);
        }

        create_colored_effect_with_event(NODE_HEADER(entity), 0x20A0A0, 0x702);
        clear_item_slot(item);
    } else {
        display_formatted_context_message(item_invalid_target_message);
        play_sound_if_enabled(AUDIO_REFUSED);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}

