#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/state.h"
#include "engine/entity.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/effect/shade.h"
#include "dungeon/level/floor_flags.h"
#include "shared/audio_commands.h"

/* Defer player use. Try to drop a refused item, losing it if placement fails.
 * Otherwise consume it even at level 99, but request a level gain only below 99. */
s32 use_level_gain_item(ActorRecord *entity, DungeonItemEntry *item, s16 action_id) {
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action_id);
        if (feed_actor_restore_mp(
                entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(entity, item);
            return 1;
        }
    }
    if (entity->creature.level < ACTOR_LEVEL_MAX) {
        entity->creature.experience = get_level_experience_threshold(entity, 0);
        entity->creature.pending_experience_low = 0;
        entity->creature.pending_experience_high = 0;
        dungeon_floor_flags |= FLOOR_LEVEL_UP_PENDING;
    }
    create_colored_effect_with_sound(NODE_HEADER(entity), 0x20F0F0, AUDIO_STAT_GAIN);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
