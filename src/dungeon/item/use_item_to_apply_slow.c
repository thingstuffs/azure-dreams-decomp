#include "shared/actor_property_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_status_ids.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/item.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/player/state.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/audio_commands.h"

/* Uses a slowing item: the player's use is deferred (returns 0). A monster that eats it may be slowed; one that
 * refuses it drops it. */
s32 use_item_to_apply_slow(ActorRecord *target, DungeonItemEntry *item, s16 use_kind) {
    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target)) {
        show_item_feeding_or_hit_message(target, item, use_kind);
        if (feed_actor_restore_mp(
                target, (species_feed_gains[target->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(target, item);
            return 1;
        }
    }

    /*
     * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 when
     * insertion fails. This nonzero test suppresses feedback for success in slot 0 and gives
     * it for failure (-1). try_apply_confusion_status uses the correct nonnegative success
     * test.
     */
    if ((set_or_clear_actor_status_slot(target, STATUS_SPEED, -10) << 16) != 0) {
        play_sound_if_enabled(AUDIO_HARM);
        if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(target, slow_applied_message);
        }
    }

    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
