#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"


#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/state.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "shared/audio_commands.h"



/* Defer the player's use, drop a refused item and otherwise try to put the target to sleep. Play the sleep sound on
 * success. */
s32 apply_sleep_item(ActorRecord *entity, DungeonItemEntry *item, s16 use_type) {
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, use_type);
        if (feed_actor_restore_mp(entity,
                          (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                          0) == 0) {
            place_actor_item(entity, item);
            return 1;
        }
    }
    if (try_apply_sleep_effect(entity, STATUS_ROLL_FORCED, 8) != 0) {
        play_sound_if_enabled(AUDIO_FALL_ASLEEP);
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
