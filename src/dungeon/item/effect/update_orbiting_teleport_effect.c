#include "shared/object_node.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "dungeon/item/effect.h"
#include "dungeon/system.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_property_flags.h"

s32 rsin();
s32 rcos(s32);

/* Updates an object's staged scale and position animation. */
void update_orbiting_teleport_effect(OrbitingTeleportEffectBody *anim, ObjectPosition *position, SpriteFrameState *sprite) {
    OrbitingTeleportEffectBody *tail_view;
    s16 exit_mode;
    s16 move_ticks;
    s16 rise_ticks;
    s16 grow_ticks;
    s32 state_or_mode;
    s16 shrink_ticks;
    s32 height_delta;
    s32 target_y;
    s32 target_x;
    s32 orbit_offset;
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
        SpriteFrameState *target_transform;
        grow_ticks = anim->phase_ticks;
        if (grow_ticks != 0) {
            grow_scale = sprite->scale_y;
            grown_scale = grow_scale + ((s32) (0x1000 - grow_scale) / grow_ticks);
            grow_height = sprite->offset_x;
            sprite->scale_x = sprite->scale_y = grown_scale;
            sprite->offset_x = (grow_height + ((s32) (0x1000
                - grow_height) / (s16) anim->phase_ticks));
            grow_target = anim->owner_sprite;
            start_scale = grow_target->scale_y;
            next_scale = start_scale + ((s32) (0x400 - start_scale) / (s16) anim->phase_ticks);
            grow_target->scale_x = grow_target->scale_y = next_scale;
            anim->shade_offset = ((u16) anim->shade_offset
                - (anim->shade_offset / (s16) anim->phase_ticks));
        }
        anim->phase_ticks--;
        if ((s16)anim->phase_ticks > 0) {
            break;
        }
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->offset_x = 0x1000;
        target_transform = anim->owner_sprite;
        target_transform->scale_x = target_transform->scale_y = 0x800;
        anim->shade_offset = 0;
        anim->phase_ticks = 0x20;
        anim->phase++;
        break;
    }
    case 1: {
        orbit_offset = rcos(anim->orbit_angle);
        orbit_center = &view_reference_entity;
        target_x = orbit_center->x.w.i + (orbit_offset >> 6);
        target_y = orbit_center->y.w.i + (rsin(anim->orbit_angle) >> 6);
        position->x.w.i = (u16) position->x.w.i + ((target_x - position->x.w.i) / 4);
        position->y.w.i = (u16) position->y.w.i + ((s32) (target_y - position->y.w.i) / 4);
        orbit_offset = (rsin(anim->orbit_offset_phase << 5, target_y) >> 6) + 0x40;
        height_delta = orbit_center->z.w.i - position->z.w.i;
        position->z.w.i = (u16) position->z.w.i + ((s32) (height_delta - orbit_offset) / 4);
        anim->orbit_angle = ((u16) anim->orbit_angle + 0x40
            + (rand() & 0x1F));
        exit_mode = anim->exit_mode;
        if (exit_mode == 0) {
            break;
        }
        anim->phase_ticks--;
        if ((s16)anim->phase_ticks > 0) {
            break;
        }
        state_or_mode = exit_mode;
        if (state_or_mode == 1 || state_or_mode == 3) {
            anim->phase_ticks = 0x10;
            anim->phase++;
        } else {
            anim->phase_ticks = 0x20;
            anim->phase += 0x10;
            play_sound_if_enabled(0x518);
        }
        break;
    }
    case 2: {
        move_ticks = anim->phase_ticks;
        if (move_ticks != 0) {
            s32 y_work;
            s32 y_step;
            s32 x_work;
            s32 x_step;

            x_work = (s32) anim->owner_sprite;
            x_step = ((SpriteFrameState *)x_work)->tile_x;
            x_work = position->x.w.i;
            x_step <<= 6;
            x_work -= 0x20;
            x_step -= x_work;
            x_step /= move_ticks;
            position->x.w.i += x_step;

            y_work = (s32) anim->owner_sprite;
            height_delta = anim->phase_ticks;
            y_step = ((SpriteFrameState *)y_work)->tile_y;
            y_work = position->y.w.i;
            y_step <<= 6;
            y_work -= 0x20;
            y_step -= y_work;
            y_step /= height_delta;
            position->y.w.i += y_step;
            position->z.w.i = (s16) ((u16) position->z.w.i
                + ((s32) (anim->owner->ground_height
                - position->z.w.i) / (s16) anim->phase_ticks));
        }
        anim->phase_ticks--;
        if ((s16)anim->phase_ticks > 0) {
            break;
        }
        anim->phase_ticks = 0x10;
        anim->phase++;
        break;
    }
    case 3: {
        shrink_ticks = anim->phase_ticks;
        if (shrink_ticks != 0) {
            shrink_scale = sprite->scale_y;
            shrunk_scale = shrink_scale - ((s32) shrink_scale / shrink_ticks);
            sprite->scale_x = sprite->scale_y = shrunk_scale;
            stretch_height = sprite->offset_x;
            sprite->offset_x = (stretch_height + ((s32) (0x2000
                - stretch_height) / (s16) anim->phase_ticks));
            shrink_target = anim->owner_sprite;
            end_scale = shrink_target->scale_y;
            final_scale = end_scale + ((s32) (0x1000 - end_scale) / (s16) anim->phase_ticks);
            shrink_target->scale_x = shrink_target->scale_y = final_scale;
            anim->shade_offset = ((u16) anim->shade_offset + ((s32) (0x400
                - anim->shade_offset) / (s16) anim->phase_ticks));
        }
        anim->phase_ticks--;
        if ((s16)anim->phase_ticks > 0) {
            break;
        }
        owner = anim->owner;
        owner->flags14 &= ~ACTOR_MOTION_HELD;
        NODE_HEADER(anim)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    case 17: {
        rise_ticks = anim->phase_ticks;
        if (rise_ticks != 0) {
            position->z.w.i = (u16) position->z.w.i + ((s32) (-0x400 - position->z.w.i) / rise_ticks);
        }
        anim->phase_ticks--;
        if ((s16)anim->phase_ticks > 0) {
            break;
        }
        owner = anim->owner;
        owner->flags14 &= ~ACTOR_MOTION_HELD;
        NODE_HEADER(anim)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    }
    if (anim->owner->flags14 & 0x100000) {
        anim->owner_position->x.w.i = position->x.w.i;
        anim->owner_position->y.w.i = position->y.w.i;
        anim->owner_position->z.w.i = position->z.w.i;
    }
    tail_view = anim;
    tail_view->orbit_offset_phase++;
    sprite->angle_z -= 0x80;
}
