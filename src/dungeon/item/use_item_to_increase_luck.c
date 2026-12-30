#include "shared/actor_property_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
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
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/shade.h"

#include "shared/dungeon_floor.h"
#include "shared/audio_commands.h"

/* Uses a luck item: raises luck by 1 up to 255. The player's use is deferred (returns 0); a refused item is dropped. */
s32 use_item_to_increase_luck(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    u8 luck;

    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action_type);
        if (feed_actor_restore_mp(
                entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(entity, item);
            return 1;
        }
    }
    luck = entity->creature.luck;
    if (luck < ACTOR_STAT_MAX) {
        entity->creature.luck = luck + 1;
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(entity, luck_increase_message);
        }
    }
    create_colored_effect_with_sound(NODE_HEADER(entity), 0x202020, AUDIO_STAT_GAIN);
    clear_item_slot(item);

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
