#include "shared/actor_status_ids.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "dungeon/item.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect.h"

#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"

#include "shared/dungeon_floor.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Try to poison the target for eight turns. The player's use is deferred (returns 0). Try to drop a refused
 * item, losing it if placement fails. */
s32 use_item_to_apply_poison(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    SpriteFrameState *sprite;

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
    sprite = NODE_HEADER(entity)->sprite;
    spawn_randomized_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                                    tile_origin(sprite->tile_y) | TILE_SIZE / 2, entity->creature.ground_height,
                                    POISON_PARTICLE_RGB, BLEND_ADD, BURST_SOUND_ON);
    /*
     * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 when
     * insertion fails. This nonzero test suppresses feedback for success in slot 0 and gives
     * it for failure (-1). try_apply_confusion_status uses the correct nonnegative success
     * test.
     */
    if ((set_or_clear_actor_status_slot(entity, STATUS_POISON, 8) != 0) &&
        (entity->creature.property_flags & ACTOR_PARTY_MEMBER)) {
        display_message_after_actor_name(entity, poison_applied_message);
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
