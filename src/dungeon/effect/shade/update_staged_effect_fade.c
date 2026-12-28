#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"
#include "sdk/libgte.h"
#include "dungeon/effect/shade/staged_fade_data.h"

#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "dungeon/effect/shade_callbacks_api.h"

/* Update the effect position, staged motion, and color fades, then mark completion. */
void update_spinning_radial_group(EffectObjectGroupsBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    GpuRectBuffer draw_params;
    s16 angle;
    s32 base_angle;
    s32 held_angle;

    base_angle = effect->object_index << 8;
    held_angle = base_angle;
    staged_fade_count++;
    if (effect->group_index != 0) {
        angle = base_angle + effect->spin_angle * 0x10;
    } else {
        angle = held_angle - effect->spin_angle * 0x10;
    }
    position->x.w.i = effect->center_x +
        ((effect->radius * rcos(angle)) >> 10);
    position->y.w.i = effect->center_y +
        ((effect->radius * rsin(angle)) >> 10);
    position->velocity_x.w.i = effect->center_x +
        ((effect->radius * rcos(angle)) >> 10);
    position->velocity_y.w.i = effect->center_y +
        ((effect->radius * rsin(angle)) >> 10);

    switch (effect->stage) {
    case 0:
        {
            s32 color;
            s32 target_color;
            s32 fade_frames;
            s32 phase_duration;
            u16 frames_left;

            if (effect->max_radius > effect->radius) {
                effect->radius++;
                color = sprite->color.c.g;
            } else {
                color = sprite->color.c.g;
            }
            target_color = effect->group_index;
            fade_frames = effect->stage_ticks;
            if (target_color != 0) {
                target_color = 0xF0;
            } else {
                target_color = 0x20;
            }
            sprite->color.c.g = color + (target_color - color) / fade_frames;
            frames_left = --effect->stage_ticks;
            if ((s16)frames_left > 0) {
                return;
            }
            phase_duration = 0x18;
            effect->stage_ticks = phase_duration; effect->stage++;
            return;
        }

    case 1:
        {
            u16 frames_left;

            position->velocity_z.w.i += effect->descent_step >> 1;
            effect->descent_step++;
            frames_left = --effect->stage_ticks;
            if ((s16)frames_left > 0) {
                return;
            }
            effect->stage_ticks = 0x10;
            effect->stage++;
            return;
        }

    case 2:
        {
            DungeonParameters *glow;
            s32 glow_color;
            s32 color_step;
            u16 frames_left;

            if ((effect->group_index == 0) &&
                (effect->object_index == 0)) {
                glow = &glow_texture_ellipse_parameters;
                glow_color = glow->radius_x;
                color_step = (0x14 - glow_color) / effect->stage_ticks;
                draw_params.words[0] = RECT_WORD(0x340, 0x100);
                draw_params.words[1] = RECT_WORD(0x20, 0x20);
                glow_color += color_step;
                glow->radius_x = glow_color;
                glow->radius_y = glow_color;
                draw_textured_ellipse(glow, &draw_params, 1, 0);
            }
            frames_left = --effect->stage_ticks;
            if ((s16)frames_left > 0) {
                return;
            }
            effect->stage_ticks = 8;
            effect->stage++;
            return;
        }

    case 3:
        {
            DungeonParameters *glow;
            s32 glow_color;
            s32 fast_color;
            s32 slow_color;
            s16 fade_step;
            s32 color_step;
            u16 angle_step;

            position->z.w.i +=
                (position->velocity_z.w.i - position->z.w.i) /
                effect->stage_ticks;
            angle_step = effect->spin_speed++;
            effect->spin_angle += angle_step;
            effect->radius +=
                ((effect->max_radius >> 1) -
                 effect->radius) / effect->stage_ticks;

            if ((effect->group_index == 0) &&
                (effect->object_index == 0)) {
                glow = &glow_texture_ellipse_parameters;
                glow_color = glow->radius_x;
                color_step = (0x10 - glow_color) /
                    effect->stage_ticks;
                draw_params.words[0] = RECT_WORD(0x340, 0x100);
                draw_params.words[1] = RECT_WORD(0x20, 0x20);
                glow_color += color_step;
                glow->radius_x = glow_color;
                glow->radius_y = glow_color;
                draw_textured_ellipse(glow, &draw_params, 1, 0);
            }
            if (effect->group_index != 0) {
                fast_color = sprite->color.c.g;
                fade_step = fast_color /
                    (effect->stage_ticks - 6);
                fast_color -= fade_step;
                sprite->color.c.g = fast_color;
                effect->stage_ticks--;
                if (effect->stage_ticks >= 7) {
                    return;
                }
            } else {
                slow_color = sprite->color.c.g;
                fade_step = slow_color /
                    effect->stage_ticks;
                slow_color -= fade_step;
                sprite->color.c.g = slow_color;
                effect->stage_ticks--;
                if (effect->stage_ticks > 0) {
                    return;
                }
            }

            NODE_MARK_REMOVE(effect);
        }

    }
}
