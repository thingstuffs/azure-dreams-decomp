#include "dungeon/actor/status.h"
#include "shared/actor_status_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_property_flags.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"

#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/item/message.h"

#include "shared/dungeon_floor.h"
#include "shared/monster_ids.h"
#include "shared/audio_commands.h"

/* Uses the MP draining item: a monster that takes it is left with no MP. The player's use is deferred (returns 0),
 * else returns 1. */
s32 apply_monster_mp_drain_item(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    s32 was_mp_empty;
    s32 flag_test;

    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }
    if (entity->creature.species >= MONSTER_HIKEWNE && entity->creature.species <= MONSTER_FROG &&
        !ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action_type);
        was_mp_empty = (entity->creature.state_flags >> 3) & 1;
        if (feed_actor_restore_mp(
                entity, (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(entity, item);
            return 1;
        }
        flag_test = was_mp_empty;
        if (flag_test != 0) {
            entity->creature.state_flags |= ACTOR_MP_EMPTY;
        }
        *(u16 *)&entity->creature.mp_fraction = 0;
        if (!(entity->creature.state_flags & ACTOR_MP_EMPTY)) {
            flag_test = entity->creature.state_flags & ACTOR_LIFTED;
            if (flag_test != 0) {
                clear_player_linked_action_flags();
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
        }
        play_sound_if_enabled(AUDIO_FEED_OR_GRAB);
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(entity, familiar_magic_drain_message);
        }
        clear_item_slot(item);
    } else if (entity->creature.species == MONSTER_PLAYER) {
        display_formatted_context_message(familiar_magic_drain_player_message);
        play_sound_if_enabled(AUDIO_REFUSED);
    } else {
        clear_item_slot(item);
        display_formatted_context_message(familiar_magic_drain_fallback_message);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
