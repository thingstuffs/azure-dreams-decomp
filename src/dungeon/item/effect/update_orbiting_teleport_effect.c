#include "shared/object_node.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "dungeon/item/effect.h"
#include "dungeon/system.h"
#include "shared/sprite_frame_state.h"

s32 rsin();
s32 rcos(s32);

/* Updates an object's staged scale and position animation. */
void update_orbiting_teleport_effect(OrbitingTeleportEffectBody *anim, ObjectPosition *position, SpriteFrameState *transform) {
    s16 exit_mode;
    s16 move_ticks;
    s16 rise_ticks;
    s16 grow_ticks;
    s16 grow_left;
    s16 orbit_left;
    s16 move_left;
    s16 finish_left;
    s32 state_or_mode;
    s16 shrink_ticks;
    s32 height_delta;
    s32 target_y;
    s32 target_x;
    s32 orbit_offset;
    s32 x_delta;
    u16 grow_scale;
    u16 grown_scale;
    u16 grow_height;
    u16 shrink_scale;
    u16 shrunk_scale;
    u16 start_scale;
    u16 next_scale;
    u16 stretch_height;
    u16 end_scale;
    u16 final_scale;
    ActorRecord *owner;
    SpriteFrameState *grow_target;
    SpriteFrameState *shrink_target;
    ObjectPosition *orbit_center;

    state_or_mode = anim->phase;
    switch (state_or_mode) {
    case 0: {
        OrbitingTeleportEffectBody *setup_state = anim;
        grow_ticks = setup_state->phase_ticks;
        if (grow_ticks != 0) {
            OrbitingTeleportEffectBody *state = anim;
            grow_scale = transform->scale_y;
            grown_scale = grow_scale + ((s32) (0x1000 - grow_scale) / grow_ticks);
            grow_height = transform->offset_x;
            transform->scale_y = grown_scale;
            transform->scale_x = grown_scale;
            transform->offset_x = (u16) (grow_height + ((s32) (0x1000
                - grow_height) / (s16) state->phase_ticks));
            grow_target = state->owner_sprite;
            start_scale = grow_target->scale_y;
            next_scale = start_scale + ((s32) (0x400 - start_scale) / (s16) state->phase_ticks);
            grow_target->scale_y = next_scale;
            grow_target->scale_x = next_scale;
            state->shade_offset = (s16) ((u16) state->shade_offset
                - ((s16) state->shade_offset / (s16) state->phase_ticks));
        }
        grow_left = (u16) setup_state->phase_ticks - 1;
        setup_state->phase_ticks = grow_left;
        if ((grow_left << 0x10) > 0) {
            break;
        }
        transform->scale_y = 0x1000U;
        transform->scale_x = 0x1000U;
        transform->offset_x = 0x1000U;
        {
            SpriteFrameState *target_transform = setup_state->owner_sprite;
            target_transform->scale_y = 0x800U;
            target_transform->scale_x = 0x800U;
        }
        setup_state->shade_offset = 0;
        setup_state->phase_ticks = 0x20;
        setup_state->phase++;
        break;
    }
    case 1: {
        OrbitingTeleportEffectBody *orbit_state = anim;
        orbit_offset = rcos(orbit_state->orbit_angle);
        orbit_center = &view_reference_entity;
        target_x = orbit_center->x.w.i + (orbit_offset >> 6);
        target_y = orbit_center->y.w.i + (rsin(orbit_state->orbit_angle) >> 6);
        x_delta = target_x - position->x.w.i;
        if (x_delta < 0) {
            x_delta += 3;
        }
        position->x.w.i = (s16) ((u16) position->x.w.i + (x_delta >> 2));
        position->y.w.i = (s16) ((u16) position->y.w.i + ((s32) (target_y - position->y.w.i) / 4));
        orbit_offset = (rsin(orbit_state->orbit_offset_phase << 5, target_y) >> 6) + 0x40;
        height_delta = orbit_center->z.w.i - position->z.w.i;
        position->z.w.i = (s16) ((u16) position->z.w.i + ((s32) (height_delta - orbit_offset) / 4));
        orbit_state->orbit_angle = (s16) ((u16) orbit_state->orbit_angle + 0x40
            + (rand() & 0x1F));
        exit_mode = orbit_state->exit_mode;
        if (exit_mode == 0) {
            break;
        }
        orbit_left = (u16) orbit_state->phase_ticks - 1;
        orbit_state->phase_ticks = orbit_left;
        if ((orbit_left << 0x10) > 0) {
            break;
        }
        state_or_mode = exit_mode;
        if (state_or_mode == 1 || state_or_mode == 3) {
            orbit_state->phase_ticks = 0x10;
            orbit_state->phase++;
        } else {
            orbit_state->phase_ticks = 0x20;
            orbit_state->phase += 0x10;
            play_sound_if_enabled(0x518);
        }
        break;
    }
    case 2: {
        OrbitingTeleportEffectBody *move_state = anim;
        move_ticks = move_state->phase_ticks;
        if (move_ticks != 0) {
            s32 x_work;
            s32 x_step;

            x_work = (s32) move_state->owner_sprite;
            x_step = ((SpriteFrameState *)((void *) x_work))->tile_x;
            x_work = position->x.w.i;
            x_step <<= 6;
            x_work -= 0x20;
            x_step -= x_work;
            x_step /= move_ticks;
            position->x.w.i = (s16) ((u16) position->x.w.i + x_step);
            {
                s32 y_work;
                s32 y_step;

                y_work = (s32) move_state->owner_sprite;
                height_delta = move_state->phase_ticks;
                y_step = ((SpriteFrameState *)((void *) y_work))->tile_y;
                y_work = position->y.w.i;
                y_step <<= 6;
                y_work -= 0x20;
                y_step -= y_work;
                y_step /= height_delta;
                position->y.w.i = (s16) ((u16) position->y.w.i + y_step);
            }
            position->z.w.i = (s16) ((u16) position->z.w.i
                + ((s32) (anim->owner->ground_height
                - position->z.w.i) / (s16) move_state->phase_ticks));
        }
        move_left = (u16) move_state->phase_ticks - 1;
        move_state->phase_ticks = move_left;
        if ((move_left << 0x10) > 0) {
            break;
        }
        move_state->phase_ticks = 0x10;
        move_state->phase++;
        break;
    }
    case 3: {
        OrbitingTeleportEffectBody *shrink_state = anim;
        shrink_ticks = shrink_state->phase_ticks;
        if (shrink_ticks != 0) {
            shrink_scale = transform->scale_y;
            shrunk_scale = shrink_scale - ((s32) shrink_scale / shrink_ticks);
            transform->scale_y = shrunk_scale;
            transform->scale_x = shrunk_scale;
            stretch_height = transform->offset_x;
            transform->offset_x = (u16) (stretch_height + ((s32) (0x2000
                - stretch_height) / (s16) shrink_state->phase_ticks));
            shrink_target = shrink_state->owner_sprite;
            end_scale = shrink_target->scale_y;
            final_scale = end_scale + ((s32) (0x1000 - end_scale) / (s16) shrink_state->phase_ticks);
            shrink_target->scale_y = final_scale;
            shrink_target->scale_x = final_scale;
            shrink_state->shade_offset = (s16) ((u16) shrink_state->shade_offset + ((s32) (0x400
                - shrink_state->shade_offset) / (s16) shrink_state->phase_ticks));
        }
        finish_left = (u16) shrink_state->phase_ticks - 1;
        shrink_state->phase_ticks = finish_left;
        if ((finish_left << 0x10) > 0) {
            break;
        }
        owner = shrink_state->owner;
        owner->flags14 = (s32) (owner->flags14 & 0xFFEFFFFF);
        NODE_HEADER(anim)->flags = (u16) (NODE_HEADER(anim)->flags | 0x8000);
        (*&object_flag_block.flags) = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
        return;
    }
    case 17: {
        OrbitingTeleportEffectBody *rise_state = anim;
        rise_ticks = rise_state->phase_ticks;
        if (rise_ticks != 0) {
            position->z.w.i = (s16) ((u16) position->z.w.i + ((s32) (-0x400 - position->z.w.i) / rise_ticks));
        }
        finish_left = (u16) rise_state->phase_ticks - 1;
        rise_state->phase_ticks = finish_left;
        if ((finish_left << 0x10) > 0) {
            break;
        }
        owner = rise_state->owner;
        owner->flags14 = (s32) (owner->flags14 & 0xFFEFFFFF);
        NODE_HEADER(anim)->flags = (u16) (NODE_HEADER(anim)->flags | 0x8000);
        (*&object_flag_block.flags) = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
        return;
    }
    }
    if (anim->owner->flags14 & 0x100000) {
        OrbitingTeleportEffectBody *post_view = anim;
        post_view->owner_position->x.w.i = (u16) position->x.w.i;
        post_view->owner_position->y.w.i = (u16) position->y.w.i;
        post_view->owner_position->z.w.i = (u16) position->z.w.i;
    }
    {
        OrbitingTeleportEffectBody *tail_view = anim;
        tail_view->orbit_offset_phase = (s16) ((u16) tail_view->orbit_offset_phase + 1);
    }
    transform->angle_z = (u16) (transform->angle_z - 0x80);
    return;
}
