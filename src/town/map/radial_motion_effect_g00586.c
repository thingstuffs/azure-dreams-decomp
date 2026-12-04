/* Radial motion effect.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AB02C.
 */
#include "engine/graphics/sprite_animation.h"
#include "town/map/radial_motion_effect_g00586.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "town/map/motion.h"
#include "engine/window.h"
#include "town/data.h"

/* Creates an effect behind the source with randomized reverse motion and launch speed. */
void *create_reverse_motion_effect(ReverseMotionSource *source_motion, u32 flags) {
    s16 *direction_y;
    s16 launch_speed;
    s16 stored_speed;
    s32 direction_index;
    s32 speed_roll;
    s32 velocity_x;
    s32 velocity_y;
    u32 direction;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    FadingEffectMotionObject *launch;
    ObjectNodeHeader *effect;

    direction = (flags >> 9) & 7;
    effect = allocate_flagged_object_node(0x212);
    if (effect != NULL) {
        motion = effect->position;
        sprite = effect->sprite;
        effect->update_callback = update_fading_effect_motion;
        register_node(effect, project_sprite_chain);
        direction_index = direction;
        motion->x.w.i = (s16) ((u16)source_motion->x - (dir_step_x[direction_index] * 0x10));
        direction_y = &dir_step_y[direction_index];
        motion->y.w.i = (s16) ((u16)source_motion->z - (*direction_y * 0x10));
        motion->z.w.i = (u16) source_motion->y;
        velocity_x = 0 - (source_motion->velocity_x * ((rand() & 1) + 2));
        launch = ((void *)effect) + 0x20;
        motion->velocity_x.v = (velocity_x / 16);
        velocity_y = 0 - (source_motion->velocity_y * ((rand() & 1) + 2));
        motion->velocity_y.v = (velocity_y / 16);
        motion->velocity_z.v = ((~rand() & 1) << 0xF);
        select_record_entry_and_value(sprite, &map_animation_sprite_entries, 0);
        sprite->color.c.b = 0xFF;
        sprite->color.c.g = 0xFF;
        sprite->color.c.r = 0xFF;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->tpage_abr = 0x60;
        sprite->flags = (u16) (sprite->flags | 0xC);
        speed_roll = scale_random_by_limit(7);
        launch_speed = speed_roll + scale_random_by_limit(7);
        launch->timer = launch_speed;
        motion->velocity_z.v = (0 - (launch_speed << 0x10));
        stored_speed = launch->timer;
        launch->velocity_z_acceleration = (s32) ((s32) (stored_speed * stored_speed) / 2);
    }
    return effect;
}

/* Spawns objects at randomized positions around a center with evenly spaced angles. */
void spawn_radial_effect_objects(ObjectPosition *center, S_800A895C_1 *spread, s32 count) {

    ReverseMotionSource record;
    s32 angle;
    s32 angle_step;
    s32 first_trig_value;
    s32 spawn_index;
    s32 angle_value;
    s32 y;
    u16 initial_y;
    ObjectPayloadView *object;

    if (count != 0) {
        angle_step = 0x1000 / count;
        angle = rand();
        initial_y = center->z.w.i;
        record.field16 = -4;
        record.y = initial_y;
        for (spawn_index = 0; spawn_index < count; spawn_index++) {
            record.x = (center->x.w.i +
                        scale_random_by_limit(spread->unk_00.u16)) -
                       (spread->unk_00.s32 / 2);
            record.z = (center->y.w.i +
                        scale_random_by_limit(spread->unk_04.u16)) -
                       (spread->unk_04.s32 / 2);
            y = ((u16)center->z.w.i +
                 scale_random_by_limit(spread->unk_08.u16)) -
                (spread->unk_08.s32 / 2);
            record.y = y;
            record.velocity_x = rcos(angle) << 5;
            first_trig_value = rsin(angle);
            {
                ReverseMotionSource *record_ptr = &record;
                first_trig_value <<= 5;
                record.velocity_y = first_trig_value;
                object = create_reverse_motion_effect(record_ptr, (s16)angle);
            }
            if (object != 0) {
                angle_value = rsin(angle) << 5;
                if (angle_value < 0) {
                    angle_value = -angle_value;
                }
                ((ObjectPosition *)object->unk_08)->velocity_z.v = -angle_value;
            }
            angle += angle_step;
        }
    }
}
