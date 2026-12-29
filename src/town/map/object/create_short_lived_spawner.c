#include "common.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "sdk/libgte.h"
#include "engine/node/allocation.h"
#include "town/map/object.h"
#include "town/map/animation.h"
#include "town/map/short_lived_particle.h"

/* The incoming velocity words hold a radius and a relative angle. Convert
 * them to Cartesian velocity before copying all six position words. */
s32 create_short_lived_spawner(ObjectPosition *source_motion, s16 duration, s16 attempts_minus_one) {
    s32 angle;
    s32 radius_fixed;
    s32 radius;
    s32 component;
    s32 trig_factor;
    ObjectNodeHeader *object;
    ShortLivedSpawnerObject *spawner;
    ObjectPosition *position;

    angle = source_motion->velocity_y.v + g_game_work.view.camera_rotation.parts.viewAngle;
    radius_fixed = source_motion->velocity_x.v;
    trig_factor = rcos(angle);
    radius = radius_fixed >> 0xC;
    component = radius * trig_factor;
    source_motion->velocity_x.v = component;
    angle = source_motion->velocity_y.v + g_game_work.view.camera_rotation.parts.viewAngle;
    trig_factor = rsin(angle);

    component = radius * trig_factor;
    source_motion->velocity_y.v = component;
    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        position = object->position;
        object->update_callback = &spawn_short_lived_objects_around_origin;
        __builtin_memcpy(position, source_motion, sizeof(*position));
        spawner = NODE_BODY(object);
        spawner->timer = duration;
        spawner->attempts_minus_one = attempts_minus_one;
    }
    return 0;
}
