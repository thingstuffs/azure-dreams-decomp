#include "shared/actor_property_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_status_ids.h"
#include "dungeon/actor/status.h"

struct ObjectNodeHeader;
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/item.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/item/message.h"
#include "dungeon/effect/shade.h"

#include "shared/dungeon_floor.h"
#include "shared/audio_commands.h"

/* Uses an item against MP drain: a monster that takes it is spared the drain for 16 turns. The player's use is
 * deferred. */
s32 use_item_to_stop_magic_drain(ActorRecord *target, DungeonItemEntry *item, s16 message_kind) {
    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target)) {
        show_item_feeding_or_hit_message(target, item, message_kind);
        if (feed_actor_restore_mp(
                target, (species_feed_gains[target->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(target, item);
            return 1;
        }

        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 when
         * insertion fails. This nonzero test suppresses feedback for success in slot 0 and gives
         * it for failure (-1). try_apply_confusion_status uses the correct nonnegative success
         * test.
         */
        if (set_or_clear_actor_status_slot(target, STATUS_NO_MP_DRAIN, 16) << 16) {
            if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
                display_message_after_actor_name(target, magic_drain_stop_message);
            }
        }
        create_colored_effect_with_event(NODE_HEADER(target), 0xE0E0E0, AUDIO_ITEM_BENEFIT);
    } else {
        display_formatted_context_message(magic_drain_stop_fallback_message);
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
