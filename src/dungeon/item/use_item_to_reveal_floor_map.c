#include "dungeon/level/floor_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/screen.h"

#include "shared/sprite_frame_state.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "shared/audio_commands.h"
#include "dungeon/player.h"

/* Applies an item to the target and removes it when consumed. */
s32 use_item_to_reveal_floor_map(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                                 struct DroppedObjectMotionBody *thrown) {
    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }

    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target)) {
        display_actor_item_status_message(target, item);
        if (feed_actor_restore_mp(target,
                                  species_feed_gains[target->creature.species] & FEED_GAIN_MASK,
                                  item) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    } else {
        display_formatted_context_message(floor_map_reveal_message);
        pack_and_submit_cell_height_levels();
        dungeon_floor_flags |= FLOOR_MAP_VIEW_HOLD;
        play_sound_if_enabled(AUDIO_ITEM_AND_MAP_EFFECT);
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
