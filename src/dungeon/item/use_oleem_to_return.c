#include "script_symbols.h"
#include "common.h"
#include "shared/game_state.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/level/request_summit_movie_or_load_floor_module.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/player/state.h"
#include "engine/runtime.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "shared/actor_property_flags.h"
#include "shared/monster_ids.h"
#include "script_symbols.h"

/* Uses an Oleem: deferred for the player; a monster of the species Dragon to Maximum starts return magic (barred to
 * party ones on floor 40 of the story dungeon before the ending). */
s32 use_oleem_to_return(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        void *message_start;
        u8 *text_cursor;
        u8 *text_end;

        if (entity->creature.species >= MONSTER_DRAGON && entity->creature.species <= MONSTER_MAXIMUM) {
            if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY && current_dungeon_floor == DUNGEON_TOP_FLOOR &&
                test_resident_bit(F_end_ending) == 0) {
                DungeonGlobalStatus *dungeon_status;
                display_formatted_context_message(familiar_return_magic_floor_restriction_message);
                dungeon_status = &g_dungeon_status;
                dungeon_status->activity_counts.parts.pending_action_count--;
                clear_item_slot(item);
                return 1;
            }
            if (create_return_magic_effect(entity) != NULL) {
                DungeonGlobalStatus *dungeon_status;
                clear_item_slot(item);
                dungeon_status = &g_dungeon_status;
                dungeon_status->activity_counts.parts.pending_action_count--;
                return 1;
            }
            return 0;
        }

        text_end = append_entity_display_text(entity, text_cursor = get_unused_text_buffer());
        message_start = text_cursor;
        text_cursor = text_end;
        clear_byte_and_advance(expand_text_control_codes(
            return_magic_refused_period,
            append_item_name_with_value(item, expand_text_control_codes(return_magic_refused_lead_text, text_cursor))));
        display_text_with_fullwidth_adjustment(message_start);
        place_actor_item(entity, item);
        return 1;
    }
    if (entity->creature.species >= MONSTER_DRAGON && entity->creature.species <= MONSTER_MAXIMUM) {
        if (create_return_magic_effect(entity) != NULL) {
            DungeonGlobalStatus *dungeon_status = &g_dungeon_status;
            dungeon_status->activity_counts.parts.pending_action_count--;
            return 1;
        }
        return 0;
    }
    show_item_feeding_or_hit_message(entity, item, action_type);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
