#include "shared/actor_status_flags.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "dungeon/monster/kid.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libc.h"
#include "dungeon/monster/kid_frames.h"






#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the attack. Phases 1 to 3 leave particles. */
enum KidAttackPhase {
    KID_ATTACK_WAIT_FRAMES = 0, /* wait for the end of the running frames; off screen do the damage at once and go to RETURN */
    KID_ATTACK_LEAP_BACK = 1, /* leap back, faster and faster */
    KID_ATTACK_SLOW_DOWN = 2, /* slow down in the air */
    KID_ATTACK_STRIKE = 3, /* fly forward and do the damage */
    KID_ATTACK_RETURN = 0xFF, /* glide back to the tile centre, spend MP, give control back */
};

/* Updates an actor's staged movement, particle effects, and return to its tile. */
/* Animates a backward leap and forward strike with particle trails, resolves damage, then recenters and
 * spends MP. */
void update_kid_leap_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *actor)
{
    s32 particle_x_offset;
    u8 *move_frames;
    s32 move_angle;
    s32 move_direction;
    u8 *idle_frames;
    s32 idle_angle;
    s32 idle_direction;
    s32 index;
    s32 return_y_speed;
    s32 return_x_speed;
    s32 random_offset;
    u16 flags;
    s32 vertical_speed;
    s32 origin_x;
    s32 origin_y;
    s32 x_speed;
    s32 y_speed;
    s32 z_speed;
    s32 color;
    void *sprite_source;
    SpriteSourceEntry *sprite_data;
    s32 x_step;
    s32 y_step;
    s32 particle_y;
    s32 heading_raw;
    ObjectNodeHeader *particle;
    KidTrailParticleBody *particle_motion;
    SpriteFrameState *sprite;

    index = FACING_DIRECTION(actor->creature.facing);
    x_step = dir_step_x[index];
    y_step = dir_step_y[index];
    body->action_timer--;

    if (body->action_phase >= KID_ATTACK_LEAP_BACK && body->action_phase <= KID_ATTACK_STRIKE) {
        index = 15;
        particle_x_offset = (x_step << 5) - 8;
        while (index >= 0) {
            particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != NULL) {
                register_node(particle, project_sprite_chain);
                particle_motion = NODE_BODY(particle);
                particle->update_callback = update_effect_trajectory_and_sprite;
                sprite = particle->sprite;
                if (body->action_phase < KID_ATTACK_STRIKE) {
                    particle_motion->translation.vx = motion->x.w.i + (rand() & 0xF) - 8;
                    random_offset = rand();
                    origin_x = -0x500;
                    particle_y = (u16) motion->y.w.i;
                    random_offset &= 0xF;
                    particle_motion->rotation.vy = origin_x;
                    particle_y += random_offset;
                    particle_y -= 8;
                } else {
                    particle_motion->translation.vx = motion->x.w.i + (rand() & 0xF) + particle_x_offset;
                    random_offset = rand();
                    origin_x = -0x200;
                    particle_y = (u16) motion->y.w.i;
                    random_offset &= 0xF;
                    particle_motion->rotation.vy = origin_x;
                    particle_y += random_offset;
                    random_offset = (y_step << 5) - 8;
                    particle_y += random_offset;
                }
                particle_motion->translation.vy = particle_y;
                particle_motion->translation.vz = motion->z.w.i + 8;
                particle_motion->rotation.vx = rand();
                heading_raw = (u16)actor->creature.facing;
                particle_motion->phase = 0;
                particle_motion->trail_parameter = 0;
                particle_motion->rotation.vz = heading_raw;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite_data = directional_effect_entries;
                sprite->frame_entry = sprite_data;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite_source = sprite_data->source;
                color = 0x00C0C0C0;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = color;
                sprite->source = sprite_source;
            }
            index--;
        }
    }

    switch (body->action_phase) {
    case KID_ATTACK_WAIT_FRAMES:
        flags = tile->flags;
        if (flags & SPRITE_OFFSCREEN) {
            body->action_phase = KID_ATTACK_RETURN;
            tile->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, tile, actor->creature.facing, 1);
            return;
        }
        if (flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            move_frames = kid_backward_leap_direction_frames;
            tile->frameTable = move_frames;
            move_angle = g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing;
            move_direction = NEAREST_DIRECTION(move_angle);
            select_sprite_entry(tile, move_frames[move_direction], 0);
            motion->velocity_x.v = (-x_step) << 0x12;
            motion->velocity_y.v = (-y_step) << 0x12;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            body->action_timer = 4;
            motion->velocity_z.v = WORLD_UNITS(-4);
            body->action_phase++;
            return;
        }
        return;

    case KID_ATTACK_LEAP_BACK:
        vertical_speed = motion->velocity_z.v;
        motion->velocity_z.v = vertical_speed + (vertical_speed >> 2);
        if (body->action_timer <= 0) {
            body->action_timer = 3;
            body->action_phase++;
            return;
        }
        return;

    case KID_ATTACK_SLOW_DOWN:
        x_speed = motion->velocity_x.v;
        y_speed = motion->velocity_y.v;
        motion->velocity_x.v = x_speed - (x_speed >> 2);
        z_speed = motion->velocity_z.v;
        motion->velocity_y.v = y_speed - (y_speed >> 2);
        motion->velocity_z.v = z_speed - (z_speed >> 2);
        if (body->action_timer <= 0) {
            body->action_timer = 7;
            motion->velocity_x.v = x_step << 0x12;
            motion->velocity_y.v = y_step << 0x12;
            motion->velocity_z.v = WORLD_UNITS(3);
            play_sound_if_enabled(AUDIO_MONSTER_LUNGE);
        } else {
            return;
        }
        body->action_phase++;
        return;

    case KID_ATTACK_STRIKE:
        motion->velocity_x.v += x_step << 0x12;
        motion->velocity_y.v += y_step << 0x12;
        if (body->action_timer < 2) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
        }
        if (body->action_timer == 1) {
            resolve_attack_damage_and_effects(actor, tile, actor->creature.facing, 1);
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }
        if (body->action_timer <= 0) {
            motion->velocity_z.v = WORLD_UNITS(-10);
            body->action_timer = 0x14;
            body->action_phase = KID_ATTACK_RETURN;
        }
        return;

    case KID_ATTACK_RETURN:
        return_x_speed = tile->tile_x << TILE_SHIFT;
        origin_x = motion->x.w.i - TILE_SIZE / 2;
        return_x_speed -= origin_x;
        return_x_speed <<= 0xF;
        return_x_speed >>= 1;
        motion->velocity_x.v = return_x_speed;
        return_y_speed = tile_origin(tile->tile_y);
        origin_y = motion->y.w.i - TILE_SIZE / 2;
        return_y_speed -= origin_y;
        return_y_speed <<= 0xF;
        return_y_speed >>= 1;
        motion->velocity_y.v = return_y_speed;
        if (body->action_timer >= 0xA) {
            motion->velocity_z.v += WORLD_UNITS(1);
        } else {
            motion->velocity_z.v = -body->height_offset.parts.high << 0xD;
        }
        if (body->action_timer > 0 && !(tile->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = 0;
        actor->creature.state_flags |= ACTOR_HOVERING;
        set_record_integer_tile_center(motion, tile->tile_x, tile->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_kid_behavior;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        motion->velocity_z.v = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->tail.scratch.kid.bob_frame = 7;
        idle_frames = kid_alt_direction_frames;
        tile->frameTable = idle_frames;
        idle_angle = g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing;
        idle_direction = NEAREST_DIRECTION(idle_angle);
        select_sprite_entry(tile, idle_frames[idle_direction], 2);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        return;

    default:
        return;
    }
}
