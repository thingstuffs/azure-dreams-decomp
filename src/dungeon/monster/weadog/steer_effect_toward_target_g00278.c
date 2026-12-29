/* Steers and fades Weadog's effect and initializes randomly offset colored objects. */
#include "dungeon/monster/weadog/steer_effect_toward_target_g00278.h"
#include "shared/object_flags.h"
#include "engine/scene.h"
#include "dungeon/monster/weadog.h"
#include "dungeon/effect/mesh.h"

/* Move the effect by one step of its velocity on each call. */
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

/* SteeringEffectWork.state controls the path and color of Weadog’s moving point. */
enum WeadogPointState {
    WEADOG_POINT_STEER = 0, /* Steer twice per tick and keep the original color */
    WEADOG_POINT_COAST_AND_FADE = 1, /* Move at the last velocity and fade until the point is removed */
};

/* Advance the effect, then move and fade it until its timer expires. */
void update_weadog_steered_fading_effect(SteeringEffectWork *effect, ObjectPosition *position, struct SpriteFrameState *sprite)
{
    s32 state;

    state = effect->state;
    effect->timer--;
    switch (state) {
    case WEADOG_POINT_STEER:
        steer_effect_toward_target(effect, position, sprite);
        steer_effect_toward_target(effect, position, sprite);
        if (effect->timer == 0) {
            effect->timer = 0x10;
            effect->fade_length = 0x10;
            effect->state++;
        }
        effect->draw_color = effect->color;
        break;
    case WEADOG_POINT_COAST_AND_FADE:
        position->x.v += effect->velocity_x;
        position->y.v += effect->velocity_y;
        position->z.v += effect->velocity_z;
        position->x.v += effect->velocity_x;
        position->y.v += effect->velocity_y;
        position->z.v += effect->velocity_z;

        effect->fade_color.c.r =
            ((u8)effect->color * effect->timer) /
            effect->fade_length;
        effect->fade_color.c.g =
            ((u8)(effect->color >> 8) * effect->timer) /
            effect->fade_length;
        effect->fade_color.c.b =
            ((u8)(effect->color >> 16) * effect->timer) /
            effect->fade_length;
        effect->draw_color = effect->fade_color.word;

        if (effect->timer <= 0) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
}

/* Creates an offset effect, advances it ten steps, and assigns a random color. */
void create_random_color_offset_effect(
    ObjectNodeHeader *parent, s16 initial_14, s32 unused, s16 timer,
    s16 offset_x, s16 offset_y, s16 offset_z)
{
    SVECTOR source_offset;
    s16 step;
    s32 color_high;
    s32 color_mid;
    SpriteFrameState *source_data;
    ObjectNodeHeader *effect;
    SteeringEffectWork *effect_data;

    effect = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = update_weadog_steered_fading_effect;

        effect->position->x.w.i =
            parent->position->x.w.i + offset_x;
        effect->position->y.w.i =
            parent->position->y.w.i + offset_y;
        effect->position->z.w.i =
            parent->position->z.w.i + offset_z;

        source_data = parent->sprite;
        if (get_sprite_attachment_offset(source_data->source, source_data, &source_offset, 0) != 0) {
            effect->position->x.w.i += source_offset.vx;
            effect->position->y.w.i += source_offset.vy;
            effect->position->z.w.i += source_offset.vz;
        }

        effect_data = NODE_BODY(effect);
        effect_data->target_x.w.i = parent->position->x.w.i;
        effect_data->target_y.w.i = parent->position->y.w.i;
        effect_data->target_z.w.i = parent->position->z.w.i;

        source_data = parent->sprite;
        if (get_sprite_attachment_offset(source_data->source, source_data, &source_offset, 0) != 0) {
            effect_data->target_x.w.i += source_offset.vx;
            effect_data->target_y.w.i += source_offset.vy;
            effect_data->target_z.w.i += source_offset.vz;
        }

        effect_data->origin_x = parent->position->x.w.i;
        effect_data->origin_y = parent->position->y.w.i;
        effect_data->origin_z = parent->position->z.w.i;

        for (step = 0; step < 10; step++) {
            steer_effect_toward_target(effect_data, effect->position, effect->sprite);
        }

        effect_data->param_14 = initial_14;
        effect_data->timer = timer;
        register_node(effect, queue_projected_points_with_additive_blend);

        color_high = rand();
        color_mid = rand();
        effect_data->color =
            ((color_high & 0xFF) << 16) |
            ((color_mid & 0xFF) << 8) |
            (rand() & 0xFF);
        effect_data->draw_color = effect_data->color;
    }
}
