#include "shared/position_query.h"
#include "town/scene/collision.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_links.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/scene/motion.h"
#include "town.h"
#include "town/event/motion.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/data.h"
#include "town/event.h"
#include "slus.h"
#include "shared/object_node_flags.h"

/* Update object motion, handle contact, and play the tile height sound. */
void update_motion_and_handle_terrain_contact(TownObjectRecord *object, struct MovingCollider *collision,
                                              ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 contact_height;
    s32 contact_height_ext;

    add_vertical_gravity(motion);
    if (motion->velocity_z.v > WORLD_UNITS(32)) {
        motion->velocity_z.v = WORLD_UNITS(32);
    }
    add_motion_deltas_to_position(motion);
    contact_height = get_min_surface_probe_capped(motion, &position_query_scratch);
    apply_bound_adjustments(collision, motion);
    resolve_collider_overlaps(collision, motion);
    contact_height_ext = contact_height;
    if (motion->z.w.i >= contact_height_ext) {
        stop_at_max_z(collision, motion, contact_height_ext);
        object->state_handlers[MOVABLE_LANDED](object, collision, motion, sprite);
    } else if (collision->contact_counts[CONTACT_MAX_Z] != 0) {
        motion->velocity_z.v = 0;
        object->state_handlers[MOVABLE_LANDED](object, collision, motion, sprite);
    }
    if ((NODE_HEADER(object)->flags & NODE_REMOVE) == 0 &&
        update_actor_surface_motion == object->state_callback) {
        s32 tile_type;

        tile_type = get_cell_height_limit_group(read_map_cell_at_world_position(
            motion->x.w.i, motion->y.w.i));
        if (tile_type != 0) {
            s16 *thresholds = terrain_height_limits;
            s16 height = motion->z.w.i;
            s16 threshold = thresholds[tile_type];

            if (height > threshold) {
                SD_Call(AUDIO_SPLASH);
            }
        }
    }
}
