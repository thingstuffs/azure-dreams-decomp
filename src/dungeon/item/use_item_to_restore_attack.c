#include "shared/object_node.h"
#include "dungeon/item.h"
#include "shared/actor_property_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/state.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "engine/entity.h"
#include "dungeon/item/effect.h"

#include "shared/dungeon_floor.h"

/* Uses an attack restoring item: sets current attack back to base. The player's use is deferred; a refused item is
 * dropped. */
s32 use_item_to_restore_attack(ActorRecord *target, DungeonItemEntry *item, s16 use_type) {
    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(target)) {
        show_item_feeding_or_hit_message(target, item, use_type);
        if (feed_actor_restore_mp(
                target, (species_feed_gains[target->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(target, item);
            return 1;
        }
    }
    create_timed_paired_particle_emitter(NODE_HEADER(target)->position, 0x2020C0, target);
    target->creature.current_attack = target->creature.base_attack;
    apply_entity_effects(&target->creature);
    if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
        display_message_after_actor_name(target, attack_restore_message);
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
