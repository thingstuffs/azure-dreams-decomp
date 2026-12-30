/* Radial motion effect. */
#include "engine/graphics/sprite_animation.h"
#include "town/map/effect/radial_fading_particles.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "town/map/motion.h"
#include "engine/window.h"
#include "town/data.h"
#include "shared/direction.h"

/* Creates an effect behind the source with randomized reverse motion and launch speed. */
ObjectNodeHeader *create_reverse_motion_effect(ObjectPosition *source_motion, u32 angle) {
    s16 launch_speed;
    s16 stored_speed;
    s32 direction_index;
    s32 speed_roll;
    s32 velocity_x;
    u32 direction;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    FadingEffectMotionObject *launch;
    ObjectNodeHeader *effect;

    direction = FACING_DIRECTION(angle);
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        motion = effect->position;
        sprite = effect->sprite;
        effect->update_callback = update_fading_effect_motion;
        register_node(effect, project_sprite_chain);
        direction_index = direction;
        motion->x.w.i = source_motion->x.w.i - (dir_step_x[direction_index] * 16);
        motion->y.w.i = source_motion->y.w.i - (*(&dir_step_y[direction_index]) * 16);
        motion->z.w.i = source_motion->z.w.i;
        velocity_x = 0 - (source_motion->velocity_x.v * ((rand() & 1) + 2));
        launch = NODE_BODY(effect);
        motion->velocity_x.v = (velocity_x / 16);
        motion->velocity_y.v = (0 - (source_motion->velocity_y.v * ((rand() & 1) + 2))) / 16;
        motion->velocity_z.v = ((~rand() & 1) << 15);
        select_record_entry_and_value(sprite, &map_animation_sprite_entries, 0);
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_CHANNEL_MAX;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        speed_roll = scale_random_by_limit(7);
        launch_speed = speed_roll + scale_random_by_limit(7);
        launch->timer = launch_speed;
        motion->velocity_z.v = (0 - (launch_speed << 16));
        stored_speed = launch->timer;
        launch->velocity_z_acceleration = stored_speed * stored_speed / 2;
    }
    return effect;
}

/* Spawns objects at randomized positions around a center with evenly spaced angles. */
void spawn_radial_effect_objects(ObjectPosition *center, IntVector3 *spread, s32 count) {

    ObjectPosition source_motion;
    s32 angle;
    s32 angle_step;
    s32 velocity_y;
    s32 spawn_index;
    s32 launch_speed;
    s32 spawn_height;
    u16 initial_z;
    ObjectNodeHeader *object;

    if (count != 0) {
        angle_step = ANGLE_FULL_TURN / count;
        angle = rand();
        initial_z = center->z.w.i;
        source_motion.velocity_z.w.i = -4;
        source_motion.z.w.i = initial_z;
        for (spawn_index = 0; spawn_index < count; spawn_index++) {
            ObjectPosition *record_ptr;

            source_motion.x.w.i = (center->x.w.i +
                                   scale_random_by_limit(spread->x)) -
                                  (spread->x / 2);
            source_motion.y.w.i = (center->y.w.i +
                                   scale_random_by_limit(spread->y)) -
                                  (spread->y / 2);
            spawn_height = ((u16)center->z.w.i +
                            scale_random_by_limit(spread->z)) -
                           (spread->z / 2);
            source_motion.z.w.i = spawn_height;
            source_motion.velocity_x.v = rcos(angle) << 5;
            velocity_y = rsin(angle);
            record_ptr = &source_motion;
            velocity_y <<= 5;
            source_motion.velocity_y.v = velocity_y;
            object = create_reverse_motion_effect(record_ptr, (s16)angle);
            if (object != NULL) {
                launch_speed = rsin(angle) << 5;
                if (launch_speed < 0) {
                    launch_speed = -launch_speed;
                }
                object->position->velocity_z.v = -launch_speed;
            }
            angle += angle_step;
        }
    }
}
