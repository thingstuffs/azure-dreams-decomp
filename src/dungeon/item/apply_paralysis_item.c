#include "common.h"
#include "shared/dungeon_item_entries.h"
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
#include "dungeon/actor/effect.h"
#include "dungeon/item.h"
#include "dungeon/data.h"
#include "shared/audio_commands.h"

/* Uses a paralysis item: the player's use is deferred (returns 0). A monster that eats it may be paralyzed; one that
 * refuses it drops it. */
s32 apply_paralysis_item(ActorRecord *target, DungeonItemEntry *item, s16 use_type) {
    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(target)) {
        show_item_feeding_or_hit_message(target, item, use_type);
        if (feed_actor_restore_mp(target,
                          (species_feed_gains[target->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                          NULL) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    }
    if (try_apply_paralysis_effect(target, STATUS_ROLL_FORCED, 8) != 0) {
        play_sound_if_enabled(AUDIO_STATUS_GIVEN);
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
