#include "shared/position_query.h"
#include "town/player/record.h"
#include "town/scene/collision.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "engine/script.h"
#include "shared/position_views.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town.h"
#include "town/event.h"
#include "town/event/object.h"
#include "town/map.h"
#include "town/data.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/position_handlers.h"
#include "town/player/state.h"
#include "town/event/state.h"
#include "town/player/input.h"
#include "town/event/motion.h"
#include "town/player/interaction_updates.h"
#include "town/system/collision/collider_overlap_tests.h"

/* Position the carried object relative to the player and resolve collisions. The player's action determines whether
 * to run an object handler, remove the object or skip dispatch. */
void position_carried_object_and_dispatch(TownObjectRecord *object, MovingCollider *collider,
                                          ObjectPosition *resolved_pos, struct SpriteFrameState *sprite) {
    TownPlayerRecord *player = &town_player_record;
    void *carried_object = player->carried_object;
    void (*action_callback)();
    s32 target_z;
    s32 dispatched;
    TownStateHandler *handlers;

    resolved_pos->x.v = view_reference_entity.x.v;
    resolved_pos->y.v = view_reference_entity.y.v;
    resolved_pos->z.v = view_reference_entity.z.v + view_reference_bounds.offset_z;

    get_min_surface_probe_capped(resolved_pos, &position_query_scratch);
    apply_bound_adjustments(collider, resolved_pos);
    resolve_collider_overlaps(collider, resolved_pos);

    target_z = view_reference_entity.z.v + view_reference_bounds.offset_z;
    if (target_z - resolved_pos->z.v >= 0x10) {
        resolved_pos->z.v =
            target_z + collider->head.bounds->size_z;
    }

    action_callback = town_player_record.action_callback;
    dispatched = 1;

    if (action_callback == update_actor_interaction_actions || action_callback == update_airborne_object_until_ground) {
        handlers = object->state_handlers;
        handlers[MOVABLE_INTERACTION](object, collider, resolved_pos, sprite);
    } else if (action_callback == update_player_with_orbit_effect_input) {
        handlers = object->state_handlers;
        handlers[MOVABLE_INPUT_MOTION](object, collider, resolved_pos, sprite);
    } else if (action_callback == slow_player_then_open_pending_item_menu) {
        handlers = object->state_handlers;
        handlers[MOVABLE_TIMED_STATE](object, collider, resolved_pos, sprite);
    } else if (action_callback == dispatch_fallback_request) {
        unlink_and_remove_scene_object(object, collider, resolved_pos, sprite);
    } else {
        if (!(action_callback == update_actor_with_interaction_state ||
              action_callback == update_actor_movement_and_interaction ||
              action_callback == update_actor_position_and_interaction ||
              action_callback == update_player_slide_until_actions_resume ||
              action_callback == steer_rising_player_and_check_throw ||
              action_callback == update_threshold_object_with_interaction ||
              action_callback == update_actor_movement_with_radial_effects ||
              action_callback == dispatch_deferred_callback || action_callback == noop_player_action ||
              is_runtime_script_or_map_change_pending() != 0) ||
            carried_object != collider) {
            handlers = object->state_handlers;
            handlers[MOVABLE_OTHER_ACTION](object, collider, resolved_pos, sprite);
        } else {
            dispatched = 0;
        }
    }
    if (dispatched != 0 && is_music_box_item(&object->item) != 0) {
        retry_sound_sequence_when_ready();
    }
}
