#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"
#include "sdk/libgte.h"
#include "dungeon/effect/shade/staged_fade_data.h"

#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "dungeon/effect/shade_callbacks_api.h"

enum {
    GLOW_GROUP_EXPAND = 0,
    GLOW_GROUP_MOVE_ENDPOINT = 1,
    GLOW_GROUP_GROW_ELLIPSE = 2,
    GLOW_GROUP_SPIN_AND_FADE = 3
};

/* Spin the two groups in opposite directions around the center. As each sprite approaches its target height, pull it
 * towards half radius and fade its green channel before removal. */
void update_spinning_radial_group(EffectObjectGroupsBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    GpuRectBuffer glow_rect;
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
    case GLOW_GROUP_EXPAND:
        {
            s32 current_green;
            s32 group_or_green;
            s32 fade_frames;
            s32 phase_duration;
            u16 frames_left;

            if (effect->max_radius > effect->radius) {
                effect->radius++;
                current_green = sprite->color.c.g;
            } else {
                current_green = sprite->color.c.g;
            }
            group_or_green = effect->group_index;
            fade_frames = effect->stage_ticks;
            if (group_or_green != 0) {
                group_or_green = 0xF0;
            } else {
                group_or_green = 0x20;
            }
            sprite->color.c.g = current_green + (group_or_green - current_green) / fade_frames;
            frames_left = --effect->stage_ticks;
            if ((s16)frames_left > 0) {
                return;
            }
            phase_duration = 0x18;
            effect->stage_ticks = phase_duration; effect->stage++;
            return;
        }

    case GLOW_GROUP_MOVE_ENDPOINT:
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

    case GLOW_GROUP_GROW_ELLIPSE:
        {
            DungeonParameters *glow;
            s32 glow_radius;
            s32 radius_step;
            u16 frames_left;

            if ((effect->group_index == 0) &&
                (effect->object_index == 0)) {
                glow = &glow_texture_ellipse_parameters;
                glow_radius = glow->radius_x;
                radius_step = (0x14 - glow_radius) / effect->stage_ticks;
                glow_rect.words[0] = RECT_WORD(0x340, 0x100);
                glow_rect.words[1] = RECT_WORD(0x20, 0x20);
                glow_radius += radius_step;
                glow->radius_x = glow_radius;
                glow->radius_y = glow_radius;
                draw_textured_ellipse(glow, &glow_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
            }
            frames_left = --effect->stage_ticks;
            if ((s16)frames_left > 0) {
                return;
            }
            effect->stage_ticks = 8;
            effect->stage++;
            return;
        }

    case GLOW_GROUP_SPIN_AND_FADE:
        {
            DungeonParameters *glow;
            s32 glow_radius;
            s32 fast_green;
            s32 slow_green;
            s16 fade_step;
            s32 radius_step;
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
                glow_radius = glow->radius_x;
                radius_step = (0x10 - glow_radius) /
                    effect->stage_ticks;
                glow_rect.words[0] = RECT_WORD(0x340, 0x100);
                glow_rect.words[1] = RECT_WORD(0x20, 0x20);
                glow_radius += radius_step;
                glow->radius_x = glow_radius;
                glow->radius_y = glow_radius;
                draw_textured_ellipse(glow, &glow_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
            }
            if (effect->group_index != 0) {
                fast_green = sprite->color.c.g;
                fade_step = fast_green /
                    (effect->stage_ticks - 6);
                fast_green -= fade_step;
                sprite->color.c.g = fast_green;
                effect->stage_ticks--;
                if (effect->stage_ticks >= 7) {
                    return;
                }
            } else {
                slow_green = sprite->color.c.g;
                fade_step = slow_green /
                    effect->stage_ticks;
                slow_green -= fade_step;
                sprite->color.c.g = slow_green;
                effect->stage_ticks--;
                if (effect->stage_ticks > 0) {
                    return;
                }
            }

            NODE_MARK_REMOVE(effect);
        }

    }
}
