/* Create randomized radial offset effects. */
#include "engine/graphics/sprite_animation.h"
#include "town/scene/common/effect/random_radial_sprite_effects.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/player.h"
#include "engine/window.h"
#include "town/person.h"
#include "town/person/offset_effect_body.h"

/* Creates an offset effect with randomized motion and initializes its appearance. */
ObjectNodeHeader *create_randomized_offset_effect(ObjectPosition *source, u32 angle) {
    u32 direction;
    SpriteFrameState *appearance;
    ObjectPosition *motion;
    ObjectNodeHeader *effect;
    PersonOffsetEffectBody *effect_params;

    angle >>= DIRECTION_SHIFT;
    direction = angle & DIRECTION_MASK;
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_params = NODE_BODY(effect);
        motion = effect->position;
        appearance = effect->sprite;
        effect->update_callback = update_person_effect_fade;
        register_node(effect, project_sprite_chain);
        motion->x.w.i = source->x.w.i - dir_step_x[direction] * 16;
        motion->y.w.i = source->y.w.i - dir_step_y[direction] * 16;
        motion->z.w.i = source->z.w.i;
        motion->velocity_x.v = -(source->velocity_x.v * ((rand() & 1) + 2)) / 16;
        motion->velocity_y.v = -(source->velocity_y.v * ((rand() & 1) + 2)) / 16;
        motion->velocity_z.v = (~rand() & 1) << 15;
        select_record_entry_and_value(appearance, &radial_sprite_entries, 0);
        appearance->color.c.r = appearance->color.c.g = appearance->color.c.b = COLOR_CHANNEL_MAX;
        appearance->scale_x = appearance->scale_y = ONE;
        appearance->tpage_abr = BLEND_ADD_QUARTER;
        appearance->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_params->ticks_left = scale_random_by_limit(7) + scale_random_by_limit(7);
    }
    return effect;
}

/* Spawn objects at randomized positions around an origin with evenly spaced angles. */
void spawn_radial_objects(ObjectPosition *origin, IntVector3 *spread, s32 count) {
    ObjectPosition record;
    s32 angle;
    s32 angle_step;
    s32 velocity_y;
    s32 object_index;
    s32 launch_speed;
    s32 spawn_height;
    u16 initial_z;
    ObjectNodeHeader *object;

    if (count != 0) {
        angle_step = ANGLE_FULL_TURN / count;
        angle = rand();
        initial_z = origin->z.w.i;
        record.velocity_z.w.i = -4;
        record.z.w.i = initial_z;
        for (object_index = 0; object_index < count; object_index++) {
            ObjectPosition *record_ptr;

            record.x.w.i = (origin->x.w.i +
                            scale_random_by_limit(spread->x)) -
                           (spread->x / 2);
            record.y.w.i = (origin->y.w.i +
                            scale_random_by_limit(spread->y)) -
                           (spread->y / 2);
            spawn_height = ((u16)origin->z.w.i -
                            scale_random_by_limit(spread->z)) -
                           (spread->z / 2);
            record.z.w.i = spawn_height;
            record.velocity_x.v = rcos(angle) << 5;
            velocity_y = rsin(angle);
            record_ptr = &record;
            velocity_y <<= 5;
            record.velocity_y.v = velocity_y;
            object = create_randomized_offset_effect(record_ptr, (s16)angle);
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
