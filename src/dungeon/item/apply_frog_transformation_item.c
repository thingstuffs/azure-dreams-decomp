#include "shared/actor_status_ids.h"
#include "shared/audio_commands.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/actor/status.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"

struct ObjectNodeHeader;
#include "shared/entity_action_selectors.h"
#include "shared/monster_ids.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/effect/shade.h"
#include "shared/dungeon_floor.h"
#include "shared/actor_status_flags.h"

/* Uses a frog item: a monster eats it and turns into a frog if it can. The player's use is deferred. */
s32 apply_frog_transformation_item(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    s32 blocked = 0;
    s32 result;
    s32 original_species;
    s32 frog_species;
    u8 *message;
    u8 *text;

    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
    } else {
        u8 *blocked_message;

        if (!ITEM_TARGET_IS_RESUMED(entity)) {
            show_item_feeding_or_hit_message(entity, item, action_type);
            if (feed_actor_restore_mp(
                    entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                    NULL) == 0) {
                place_actor_item(entity, item);
                return 1;
            }
        }

        if (entity->creature.species < MONSTER_FROG) {
            if (entity->creature.species == MONSTER_MANOEVA) {
                if ((entity->action_data.nodes[0] != NULL) || (entity->tail.scratch.manoeva.linked_child_count != 0)) {
                    blocked = 1;
                }
                result = blocked;
            } else {
                result = blocked;
            }
            if (result) {
                u8 *warning;

                text = get_unused_text_buffer();
                warning = text;
                text = expand_text_control_codes(frog_transformation_blocked_lead_text, warning);
                text = append_entity_display_text(entity, text);
                text = expand_text_control_codes(frog_transformation_period, text);
                clear_byte_and_advance(text);
                display_text_with_fullwidth_adjustment(warning);

                clear_item_slot(item);
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                return 1;
            }

            original_species = entity->creature.species;
            if (entity->creature.state_flags & ACTOR_LIFTED) {
                NODE_HEADER(entity)->sprite->depth_bias = 0;
            }
            if (set_or_clear_actor_status_slot(entity, STATUS_FROG, 32) >= 0) {
                frog_species = entity->creature.species;
                message = get_unused_text_buffer();
                entity->creature.species = original_species;
                text = append_entity_display_text(entity, message);
                entity->creature.species = frog_species;
                text = expand_text_control_codes(frog_transformation_message, text);
            } else {
                message = get_unused_text_buffer();
                text = expand_text_control_codes(frog_transformation_fallback_message, message);
            }
            clear_byte_and_advance(text);
            display_text_with_fullwidth_adjustment(message);
            create_colored_effect_with_event(NODE_HEADER(entity), 0x20A0A0, AUDIO_FROG);
        } else {
            blocked = 1;
        }
        result = blocked;
        if (!result) {
            clear_item_slot(item);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            return 1;
        }
        text = get_unused_text_buffer();
        blocked_message = text;
        text = expand_text_control_codes(frog_transformation_blocked_lead_text, blocked_message);
        text = append_entity_display_text(entity, text);
        text = expand_text_control_codes(frog_transformation_period, text);
        clear_byte_and_advance(text);
        display_text_with_fullwidth_adjustment(blocked_message);
        clear_item_slot(item);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        return 1;
    }
    return 0;
}
