/* Steers and fades Weadog's effect and initializes randomly offset colored objects. */
#include "dungeon/monster/weadog/steer_effect_toward_target_g00278.h"
#include "shared/object_flags.h"
#include "engine/scene.h"
#include "dungeon/monster/weadog.h"

/* Advance position, clamp velocity, and steer acceleration toward the target. */
/* Clamps the effect's speed on all three axes and steers it toward stored coordinates, reducing
 * acceleration near the target. */
void steer_effect_toward_target(SteeringEffectWork *motion, ObjectPosition *position, struct SpriteFrameState *sprite)
{
    s32 target_delta;
    position->x.v += motion->velocity_x;
    position->y.v += motion->velocity_y;
    position->z.v += motion->velocity_z;

    motion->velocity_x += motion->accel_x;
    motion->velocity_y += motion->accel_y;
    motion->velocity_z += motion->accel_z;

    if (motion->velocity_x > 0x40000) {
        motion->velocity_x = 0x40000;
    }
    if (motion->velocity_x < -0x40000) {
        motion->velocity_x = -0x40000;
    }
    if (motion->velocity_y > 0x40000) {
        motion->velocity_y = 0x40000;
    }
    if (motion->velocity_y < -0x40000) {
        motion->velocity_y = -0x40000;
    }
    if (motion->velocity_z > 0x40000) {
        motion->velocity_z = 0x40000;
    }
    if (motion->velocity_z < -0x40000) {
        motion->velocity_z = -0x40000;
    }

    if (motion->target_x.w.i > position->x.w.i) {
        target_delta = motion->target_x.w.i - position->x.w.i;
        if (target_delta < 0) {
            target_delta = -target_delta;
        }
        motion->accel_x = (target_delta >= 17) ? 0x10000 : 0x1000;
    } else {
        target_delta = motion->target_x.w.i - position->x.w.i;
        if (target_delta < 0) {
            target_delta = -target_delta;
        }
        motion->accel_x = (target_delta >= 17) ? -0x10000 : -0x1000;
    }

    if (motion->target_y.w.i > position->y.w.i) {
        target_delta = motion->target_y.w.i - position->y.w.i;
        if (target_delta < 0) {
            target_delta = -target_delta;
        }
        motion->accel_y = (target_delta >= 17) ? 0x10000 : 0x1000;
    } else {
        target_delta = motion->target_y.w.i - position->y.w.i;
        if (target_delta < 0) {
            target_delta = -target_delta;
        }
        motion->accel_y = (target_delta >= 17) ? -0x10000 : -0x1000;
    }

    if (motion->target_z.w.i > position->z.w.i) {
        target_delta = motion->target_z.w.i - position->z.w.i;
        if (target_delta < 0) {
            target_delta = -target_delta;
        }
        if (target_delta >= 17) {
            motion->accel_z = 0x10000;
        } else {
            motion->accel_z = 0x1000;
        }
    } else {
        target_delta = motion->target_z.w.i - position->z.w.i;
        if (target_delta < 0) {
            target_delta = -target_delta;
        }
        if (target_delta >= 17) {
            motion->accel_z = -0x10000;
        } else {
            motion->accel_z = -0x1000;
        }
    }

}

/* Advance the effect, then move and fade it until its timer expires. */
void update_weadog_steered_fading_effect(SteeringEffectWork *effect, ObjectPosition *position, struct SpriteFrameState *sprite)
{
    s32 state;

    state = effect->state;
    effect->timer = effect->timer - 1;
    switch (state) {
    case 0:
        steer_effect_toward_target(effect, position, sprite);
        steer_effect_toward_target(effect, position, sprite);
        if (effect->timer == 0) {
            effect->timer = 0x10;
            effect->fade_length = 0x10;
            effect->state++;
        }
        effect->draw_color = effect->color.at00.v;
        break;
    case 1:
        position->x.v += effect->velocity_x;
        position->y.v += effect->velocity_y;
        position->z.v += effect->velocity_z;
        position->x.v += effect->velocity_x;
        position->y.v += effect->velocity_y;
        position->z.v += effect->velocity_z;

        effect->fade_color.at00.v =
            (effect->color.at00u.v * effect->timer) /
            effect->fade_length;
        effect->fade_color.at01.v =
            (effect->color.at01.v * effect->timer) /
            effect->fade_length;
        effect->fade_color.at02.v =
            (effect->color.at02.v * effect->timer) /
            effect->fade_length;
        effect->draw_color = effect->fade_color.at00u.v;

        if (effect->timer <= 0) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}

/* Creates an offset effect, advances it ten steps, and assigns a random color. */
void create_random_color_offset_effect(
    ObjectNodeHeader *parent, s16 initial_14, s32 unused, s16 initial_32,
    s16 offset_x, s16 offset_y, s16 offset_z)
{
    s16 held_offset_x = offset_x;
    s16 held_offset_y = offset_y;
    s16 held_offset_z = offset_z;
    SVECTOR source_offset;
    s16 step;
    s32 color_high;
    s32 color_mid;
    SpriteFrameState *source_data;
    ObjectNodeHeader *effect;
    SteeringEffectWork *effect_data;

    effect = allocate_list_node(0x211, &parent->next);
    if (effect != NULL) {
        effect->update_callback = D_801712C4;

        effect->position->x.w.i =
            parent->position->x.w.i + held_offset_x;
        effect->position->y.w.i =
            parent->position->y.w.i + held_offset_y;
        effect->position->z.w.i =
            parent->position->z.w.i + held_offset_z;

        source_data = parent->sprite;
        if (resolve_record_orientation_or_fallback(source_data->source, source_data, &source_offset, 0) != 0) {
            effect->position->x.w.i += source_offset.vx;
            effect->position->y.w.i += source_offset.vy;
            effect->position->z.w.i += source_offset.vz;
        }

        effect_data = NODE_BODY(effect);
        effect_data->target_x.w.i = parent->position->x.w.i;
        effect_data->target_y.w.i = parent->position->y.w.i;
        effect_data->target_z.w.i = parent->position->z.w.i;

        source_data = parent->sprite;
        if (resolve_record_orientation_or_fallback(source_data->source, source_data, &source_offset, 0) != 0) {
            effect_data->target_x.w.i += source_offset.vx;
            effect_data->target_y.w.i += source_offset.vy;
            effect_data->target_z.w.i += source_offset.vz;
        }

        effect_data->origin_x = parent->position->x.w.i;
        effect_data->origin_y = parent->position->y.w.i;
        effect_data->origin_z = parent->position->z.w.i;

        step = 0;
        do {
            steer_effect_toward_target(effect_data, effect->position, effect->sprite);
            step++;
        } while (step < 10);

        effect_data->param_14 = initial_14;
        effect_data->timer = initial_32;
        register_node(effect, D_80170ED8);

        color_high = rand();
        color_mid = rand();
        effect_data->color.at00.v =
            ((color_high & 0xFF) << 16) |
            ((color_mid & 0xFF) << 8) |
            (rand() & 0xFF);
        effect_data->draw_color = effect_data->color.at00.v;
    }
}
