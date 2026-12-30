#include "shared/actor_property_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/state.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "engine/entity.h"
#include "shared/audio_commands.h"

/* Use an item that lowers attack by 1, never below 1, and finish item use. The player defers it; a monster that does
 * not eat it has it dropped. */
s32 use_item_to_lower_attack(ActorRecord *entity, DungeonItemEntry *item, s16 action) {
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action);
        if (feed_actor_restore_mp(
                entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(entity, item);
            return 1;
        }
    }

    if (entity->creature.current_attack >= 2) {
        play_sound_if_enabled(AUDIO_HARM);
        entity->creature.current_attack--;
        apply_entity_effects(&entity->creature);
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(entity, attack_decrease_message);
        }
    }

    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
