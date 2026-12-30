#include "dungeon/actor/status.h"
#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"

#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"

#include "shared/dungeon_floor.h"

/* Uses a level-lowering item. The player's use is only queued (returns 0); another actor that eats it may lose a
 * level, one that refuses it drops it. */
s32 use_item_to_lower_level(ActorRecord *entity, DungeonItemEntry *item, s16 action) {
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action);
        if (feed_actor_restore_mp(
                entity,
                (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                NULL) == 0) {
            place_actor_item(entity, item);
            return 1;
        }
    }
    if (lower_entity_level(entity, 1) == 0) {
        display_message_after_actor_name(entity, level_decrease_message);
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
