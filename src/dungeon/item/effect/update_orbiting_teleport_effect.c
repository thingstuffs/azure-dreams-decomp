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
#include "sdk/libgte.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"

enum {
    TELEPORT_GROW_SHELL = 0,
    TELEPORT_ORBIT = 1,
    TELEPORT_TO_TILE = 2,
    TELEPORT_RESTORE_OWNER = 3,
    TELEPORT_ASCEND = 17
};

/* Carries the held owner in orbit around the player until told to leave, then sets it down on its tile or lifts it
 * away, and releases it. */
void update_orbiting_teleport_effect(OrbitingTeleportEffectBody *anim, ObjectPosition *position, SpriteFrameState *sprite) {
    OrbitingTeleportEffectBody *anim_alias;
    s16 exit_mode;
    s16 move_ticks;
    s16 rise_ticks;
    s16 grow_ticks;
    s32 state_or_mode;
    s16 shrink_ticks;
    s32 delta_or_ticks;
    s32 target_y;
    s32 target_x;
    s32 orbit_cos;
    s32 orbit_lift;
    u16 grow_scale;
    u16 grown_scale;
    u16 grow_offset_x;
    u16 shrink_scale;
    u16 shrunk_scale;
    u16 owner_entry_scale;
    u16 next_owner_scale;
    u16 shrink_offset_x;
    u16 owner_scale;
    u16 owner_restore_scale;
    ActorRecord *owner;
    SpriteFrameState *entry_owner_sprite;
    SpriteFrameState *restoring_sprite;
    ObjectPosition *orbit_center;

    state_or_mode = anim->phase;
    switch (state_or_mode) {
    case TELEPORT_GROW_SHELL: {
        SpriteFrameState *owner_sprite_at_entry_end;
        grow_ticks = anim->phase_ticks;
        if (grow_ticks != 0) {
            grow_scale = sprite->scale_y;
            grown_scale = grow_scale + ((ONE - grow_scale) / grow_ticks);
            grow_offset_x = sprite->offset_x;
            sprite->scale_x = sprite->scale_y = grown_scale;
            sprite->offset_x = grow_offset_x + ((0x1000
                - grow_offset_x) / anim->phase_ticks);
            entry_owner_sprite = anim->owner_sprite;
            owner_entry_scale = entry_owner_sprite->scale_y;
            next_owner_scale = owner_entry_scale + ((0x400 - owner_entry_scale) / anim->phase_ticks);
            entry_owner_sprite->scale_x = entry_owner_sprite->scale_y = next_owner_scale;
            anim->shade_offset -= anim->shade_offset / anim->phase_ticks;
        }
        anim->phase_ticks--;
        if (anim->phase_ticks > 0) {
            break;
        }
        sprite->scale_y = ONE;
        sprite->scale_x = ONE;
        sprite->offset_x = 0x1000;
        owner_sprite_at_entry_end = anim->owner_sprite;
        owner_sprite_at_entry_end->scale_x = owner_sprite_at_entry_end->scale_y = ONE / 2;
        anim->shade_offset = 0;
        anim->phase_ticks = 0x20;
        anim->phase++;
        break;
    }
    case TELEPORT_ORBIT: {
        orbit_cos = rcos(anim->orbit_angle);
        orbit_center = &view_reference_entity;
        target_x = orbit_center->x.w.i + (orbit_cos >> 6);
        target_y = orbit_center->y.w.i + (rsin(anim->orbit_angle) >> 6);
        position->x.w.i += (target_x - position->x.w.i) / 4;
        position->y.w.i += (target_y - position->y.w.i) / 4;
        orbit_lift = (rsin(anim->orbit_offset_phase << 5) >> 6) + 0x40;
        delta_or_ticks = orbit_center->z.w.i - position->z.w.i;
        position->z.w.i += (delta_or_ticks - orbit_lift) / 4;
        anim->orbit_angle = ((u16) anim->orbit_angle + 0x40
            + (rand() & 0x1F));
        exit_mode = anim->exit_mode;
        if (exit_mode == TELEPORT_HOLD_ORBIT) {
            break;
        }
        anim->phase_ticks--;
        if (anim->phase_ticks > 0) {
            break;
        }
        state_or_mode = exit_mode;
        if (state_or_mode == TELEPORT_ORBIT || state_or_mode == TELEPORT_RELOCATE) {
            anim->phase_ticks = 0x10;
            anim->phase++;
        } else {
            anim->phase_ticks = 0x20;
            anim->phase += 0x10;
            play_sound_if_enabled(AUDIO_LAUNCH);
        }
        break;
    }
    case TELEPORT_TO_TILE: {
        move_ticks = anim->phase_ticks;
        if (move_ticks != 0) {
            SpriteFrameState *owner_sprite = anim->owner_sprite;

            position->x.w.i += ((owner_sprite->tile_x << TILE_SHIFT) + TILE_SIZE / 2 - position->x.w.i) / move_ticks;
            owner_sprite = anim->owner_sprite;
            delta_or_ticks = anim->phase_ticks;
            position->y.w.i += ((owner_sprite->tile_y << TILE_SHIFT) + TILE_SIZE / 2 - position->y.w.i) / delta_or_ticks;
            position->z.w.i += (anim->owner->creature.ground_height - position->z.w.i) / anim->phase_ticks;
        }
        anim->phase_ticks--;
        if (anim->phase_ticks > 0) {
            break;
        }
        anim->phase_ticks = 0x10;
        anim->phase++;
        break;
    }
    case TELEPORT_RESTORE_OWNER: {
        shrink_ticks = anim->phase_ticks;
        if (shrink_ticks != 0) {
            shrink_scale = sprite->scale_y;
            shrunk_scale = shrink_scale - (shrink_scale / shrink_ticks);
            sprite->scale_x = sprite->scale_y = shrunk_scale;
            shrink_offset_x = sprite->offset_x;
            sprite->offset_x = shrink_offset_x + ((0x2000
                - shrink_offset_x) / anim->phase_ticks);
            restoring_sprite = anim->owner_sprite;
            owner_scale = restoring_sprite->scale_y;
            owner_restore_scale = owner_scale + ((ONE - owner_scale) / anim->phase_ticks);
            restoring_sprite->scale_x = restoring_sprite->scale_y = owner_restore_scale;
            anim->shade_offset += (0x400 - anim->shade_offset) / anim->phase_ticks;
        }
        anim->phase_ticks--;
        if (anim->phase_ticks > 0) {
            break;
        }
        owner = anim->owner;
        owner->creature.property_flags &= ~ACTOR_MOTION_HELD;
        NODE_MARK_REMOVE(anim);
        return;
    }
    case TELEPORT_ASCEND: {
        rise_ticks = anim->phase_ticks;
        if (rise_ticks != 0) {
            position->z.w.i += (-0x400 - position->z.w.i) / rise_ticks;
        }
        anim->phase_ticks--;
        if (anim->phase_ticks > 0) {
            break;
        }
        owner = anim->owner;
        owner->creature.property_flags &= ~ACTOR_MOTION_HELD;
        NODE_MARK_REMOVE(anim);
        return;
    }
    }
    if (anim->owner->creature.property_flags & ACTOR_MOTION_HELD) {
        anim->owner_position->x.w.i = position->x.w.i;
        anim->owner_position->y.w.i = position->y.w.i;
        anim->owner_position->z.w.i = position->z.w.i;
    }
    anim_alias = anim;
    anim_alias->orbit_offset_phase++;
    sprite->angle_z -= 0x80;
}
