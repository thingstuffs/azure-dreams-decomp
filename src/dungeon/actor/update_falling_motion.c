#include "town.h"
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/scene/motion.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "town/map.h"
#include "slus.h"

#include "town/map/position.h"

/* Updates motion, handles ground contact, and checks the tile height limit. */
#include "dungeon/actor_callbacks_api.h"
#include "shared/object_node_flags.h"

void update_falling_motion(TownObjectRecord *owner, MovingCollider *actor, ObjectPosition *motion,
                           SpriteFrameState *sprite) {
    s16 ground_height;
    s32 ground_height_s32;

    add_vertical_gravity(motion);
    if (motion->velocity_z.v > WORLD_UNITS(32)) {
        motion->velocity_z.v = WORLD_UNITS(32);
    }
    add_motion_deltas_to_position(motion);
    ground_height = get_min_surface_probe_capped(motion, &position_query_scratch);
    apply_bound_adjustments(actor, motion);
    resolve_collider_overlaps(actor, motion);
    ground_height_s32 = ground_height;
    if (motion->z.w.i >= ground_height_s32) {
        stop_at_max_z(actor, motion, ground_height_s32);
        owner->state_handlers[MOVABLE_LANDED](owner, actor, motion, sprite);
    } else if (actor->contact_counts[CONTACT_MAX_Z] != 0) {
        motion->velocity_x.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_z.v = 0;
        owner->state_handlers[MOVABLE_LANDED](owner, actor, motion, sprite);
    }
    if ((NODE_HEADER(owner)->flags & NODE_REMOVE) == 0 &&
        owner->state_callback == actor_surface_callback_address) {
        s32 tile_type;

        tile_type = get_cell_height_limit_group(read_map_cell_at_world_position(
            motion->x.w.i, motion->y.w.i));
        if (tile_type != 0) {
            s16 height = motion->z.w.i;
            s16 height_limit = terrain_height_limits[tile_type];

            if (height > height_limit) {
                SD_Call(AUDIO_SPLASH);
            }
        }
    }
}
