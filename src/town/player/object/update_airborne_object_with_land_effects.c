#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "town/person/effects.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/player/object.h"
#include "town/player/position.h"
#include "town/system.h"
struct TownObj;
struct SVECTOR;

#include "town/player/action_initializers.h"
#include "town/map/surface_queries.h"

/* Steers the airborne player under gravity; on landing plays a sound and returns to standing, with radial effects
 * on the ground surface. */
void update_airborne_object_with_land_effects(TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite)
{
    s16 ground_height;

    resolve_collision_axis_order(motion);
    store_input_angle(player);
    accelerate_toward_input_with_speed_cap(motion);
    ground_height = query_capped_surface_height(motion, &position_query_scratch);

    if (motion->z.w.i >= ground_height) {
        play_overlay_height_sound();
        set_height_and_slope_velocity(motion, ground_height, &position_query_scratch);
        spawn_person_radial_effects(motion);
        start_player_standing(player, motion, sprite);
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        play_overlay_height_sound();
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion(motion);
        start_player_standing(player, motion, sprite);
    } else {
        add_vertical_gravity(motion);
    }
}
