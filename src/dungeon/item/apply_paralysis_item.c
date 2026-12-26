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

/* Handle item use on a target, deferring the player action or consuming the item. */
s32 apply_paralysis_item(ActorRecord *target, DungeonItemEntry *item, s16 use_type) {
    if (target == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)target)->pending_item_action = item;
        begin_deferred_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }
    if ((u32)target < KSEG1_BASE) {
        display_item_status_message(target, item, use_type);
        if (feed_actor_restore_mp(target,
                          (entity_action_selectors[target->species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                          0) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    }
    if (try_apply_paralysis_effect(target, 0x400, 8) != 0) {
        play_sound_if_enabled(AUDIO_STATUS_GIVEN);
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
