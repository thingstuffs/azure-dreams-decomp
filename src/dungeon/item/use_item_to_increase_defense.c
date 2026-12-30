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
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "engine/entity.h"
#include "dungeon/effect/shade.h"

#include "shared/dungeon_floor.h"
#include "shared/audio_commands.h"

/* Uses a defense item: raises defense by 1 if it is not lowered, and restores 1 point of lowered defense. The
 * player's use is deferred. */
s32 use_item_to_increase_defense(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    u32 current_stat_copy;
    u8 current_stat;
    u8 stat;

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

    if (entity->creature.current_defense == entity->creature.base_defense) {
        stat = entity->creature.defense;
        if (stat < ACTOR_STAT_MAX) {
            entity->creature.defense = stat + 1;
            apply_entity_effects(&entity->creature);
        }
    }

    current_stat = entity->creature.current_defense;
    current_stat_copy = current_stat & 0xFF;
    if (current_stat_copy < ACTOR_STAT_MAX && current_stat_copy < entity->creature.base_defense) {
        entity->creature.current_defense = current_stat + 1;
    }

    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        display_message_after_actor_name(entity, defense_increase_message);
    }
    create_colored_effect_with_sound(NODE_HEADER(entity), 0x20F020, AUDIO_STAT_GAIN);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
