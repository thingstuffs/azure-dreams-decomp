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

/* Applies an entity action, updates its state, and displays the result. */
s32 apply_item_and_update_matching_actor_state(ActorRecord *entity, DungeonItemEntry *action_id, s16 action_arg) {
    s16 match_state;
    void *message_id;
    u16 type_flags;
    u8 update_count;

    match_state = 0;
    if (entity == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)entity)->pending_item_action = action_id;
        begin_deferred_item_action(entity, ((&view_reference_entity)), ((&reference_tile_object)), entity);
        return 0;
    }

    if ((u32)entity <= 0x9FFFFFFFU) {
        display_item_status_message(entity, action_id, action_arg);

        if (entity->mp == entity->max_mp) {
            match_state = 1;
        }

        type_flags = entity_action_selectors[entity->species];
        if ((feed_actor_restore_mp(entity, ((u32)type_flags >> 8) & 3, action_id) << 16) == 0) {
            place_actor_item(entity, action_id);
            return 1;
        }

        if (match_state != 0) {
            update_count = entity->level_max_mp;
            if (update_count < 0xFF) {
                entity->level_max_mp = update_count + 1;
                apply_entity_effects(entity);
            }
        }

        if ((entity->flags14 & ACTOR_PARTY_MEMBER) != 0) {
            if (match_state == 0) {
                if (entity->mp != entity->max_mp) {
                    match_state = -1;
                }
            }

            message_id = get_unused_text_buffer();
            if (match_state < 0) {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_partial_mp_suffix_text,
                                            append_entity_display_text(entity, message_id)));
            } else if (match_state != 0) {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_max_mp_growth_suffix_text,
                                            append_entity_display_text(entity, message_id)));
            } else {
                clear_byte_and_advance(expand_text_control_codes(familiar_feed_full_mp_suffix_text,
                                            append_entity_display_text(entity, message_id)));
            }
            display_text_with_fullwidth_adjustment(message_id);
        }

        create_colored_effect_with_event(NODE_HEADER(entity), 0x20A0A0, 0x702);
        clear_item_slot(action_id);
    } else {
        display_formatted_context_message(item_invalid_target_message);
        play_sound_if_enabled(0x506);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}

