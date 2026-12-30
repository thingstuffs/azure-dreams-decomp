#include "script_symbols.h"
#include "shared/entity_action_selectors.h"
#include "shared/game_state.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/level/request_summit_movie_or_load_floor_module.h"

#include "dungeon/data.h"

#include "dungeon/player/item.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "engine/runtime.h"
#include "dungeon/item/message.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "script_symbols.h"
#include "dungeon/player.h"

/* Uses a Wind Crystal: casts return magic (barred on floor 40 of the story dungeon before the ending), or a monster
 * eats it, or thrown it attacks. */
s32 use_wind_crystal_to_return(ActorRecord *entity, DungeonItemEntry *item, s16 action_type,
                               struct DroppedObjectMotionBody *thrown) {
    SpriteFrameState *sprite;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(entity, &view_reference_entity, &reference_tile_object, NULL);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        display_actor_item_status_message(entity, item);
        if (feed_actor_restore_mp(entity, species_feed_gains[entity->creature.species] & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(entity, item);
            return 1;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    } else {
        if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY && current_dungeon_floor == DUNGEON_TOP_FLOOR &&
            test_resident_bit(F_end_ending) == 0) {
            display_formatted_context_message(return_magic_floor_restriction_message);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            clear_item_slot(item);
            return 1;
        }
        sprite = NODE_HEADER(entity)->sprite;
        if (create_five_point_effect(sprite->tile_x, sprite->tile_y, entity->creature.ground_height,
                                     return_effect_sprite_source, 0x2800, RETURN_EFFECT_COLOR,
                                     begin_return_magic_for_player_and_familiars) == NULL) {
            return 0;
        }
        display_formatted_context_message(return_magic_cast_message);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    clear_item_slot(item);
    return 1;
}
