#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/monster/noise/advance_action_and_spawn_random_effects.h"
#include "shared/actor_action_flags.h"
#include "dungeon/monster/noise/directional_attack_frames.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/blume.h"
#include "dungeon/effect/screen.h"

/* Advance the action animation and spawn pairs of effects with randomized velocities. */
/* Times Noise's attack, emits particle pairs on ticks 9-13, resolves damage at tick 11, and spends MP on
 * completion. */
void advance_action_and_spawn_random_effects(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR spawn_offset;
    u16 position[3];
    NoiseProjectionWork effect_work;
    s32 projection_aux;
    s32 projection_flags;
    ObjectNodeHeader *owner;
    u16 spawn_count;                                       /* compiler-managed */
    u8 *directions;
    u16 *position_ptr;
    s32 *screen_pos;
    s16 next_count;
    s32 effect_depth;
    s32 random_value;
    s32 velocity_base;
    s32 vertical_speed;
    u16 effect_tick;
    u16 wait_tick;
    u16 spawn_tick;
    u8 animation;
    s32 state;
    SpriteFrameState *owner_sprite;
    ObjectPosition *effect_motion;
    SpriteFrameState *effect_sprite;
    NoiseAttackParticleBody *effect_data;
    ObjectNodeHeader *effect;
    PackedDirectionOffsets *direction_source = &noise_attack_direction_steps;

    effect_work.steps = *direction_source;
    owner = NODE_HEADER(action);
    state = action->action_phase;
    switch (state) {
    case 0:
    if (sprite->flags & 0x8000) {
        action->action_phase = 3U;
        sprite->flags = (u16) (sprite->flags | 0x6000);
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        return;
    }
    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    action->action_timer = 0U;
    action->action_phase = (u8) (action->action_phase + 1);
    return;

    case 1:
    wait_tick = action->action_timer + 1;
    action->action_timer = wait_tick;
    if (((s16) wait_tick != 4) && !(sprite->flags & 0x8000)) {
        return;
    }
    (sprite->frameTable) = noise_frame_set_1;
    select_sprite_entry(sprite, noise_frame_set_1[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);

    action->action_timer = 0U;
    action->action_phase = (u8) (action->action_phase + 1);
    return;

    case 2:
    effect_tick = action->action_timer + 1;
    action->action_timer = effect_tick;
    if (((s16) effect_tick == 0x11) || (sprite->flags & 0x8000)) {
        action->action_timer = 0U;
        action->action_phase = (u8) (action->action_phase + 1);
    }
    if ((action->action_timer == 0xB) || (sprite->flags & 0x8000)) {
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
    }
    if (sprite->flags & 0xE000) {
        (sprite->frameTable) = noise_attack_followup_direction_frames;
        select_sprite_entry(sprite, noise_attack_followup_direction_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
    }
    spawn_tick = action->action_timer;
    if ((u32) (spawn_tick - 9) < 5U) {
        if ((s16) spawn_tick == 9) {
            play_sound_if_enabled(0x810);
        }
        directions = (u8 *)&effect_work.steps;
        position_ptr = &position;
        spawn_count = 0;
        screen_pos = &effect_work.screen_xy;
        do {
            effect = allocate_list_node(0x112, &scene_object_list_anchor.next);
            effect_data = NODE_BODY(effect);
            if (effect != NULL) {
                effect_data->remaining = 0x19;
                effect_data->initial_count = 0x19;
                /* This address holds damp_and_fade_effect_sprite in the Noise overlay. */
                effect->update_callback = &project_sprite_entries_to_quads;
                effect_data->anchor = motion;
                effect_data->facing = actor->facing;
                effect_sprite = effect->sprite;
                *effect_sprite = *sprite;
                effect_sprite->scale_y = 0;
                effect_sprite->scale_x = 0;
                effect_sprite->color.c.b = 0x80;
                effect_sprite->color.c.g = 0x80;
                effect_sprite->color.c.r = 0x80;
                register_node(effect, project_sprite_chain);
                animation = noise_particle_frames;
                effect_sprite->frameTable = &noise_particle_frames;
                select_sprite_entry(effect_sprite, animation, 0);
                effect_motion = effect->position;
                effect_motion->x.w.i = (u16) motion->x.w.i;
                effect_motion->y.w.i = (u16) motion->y.w.i;
                effect_motion->z.w.i = (u16) motion->z.w.i;
                owner_sprite = owner->sprite;
                if (resolve_record_orientation_or_fallback(owner_sprite->source, owner_sprite, &spawn_offset, 0) != 0) {
                    effect_motion->x.w.i = (u16) (((u16)(effect_motion->x.w.i))
                        + spawn_offset.vx);
                    effect_motion->y.w.i = (u16) (((u16)(effect_motion->y.w.i))
                        + spawn_offset.vy);
                    effect_motion->z.w.i = (u16) (((u16)(effect_motion->z.w.i))
                        + spawn_offset.vz);
                }
                effect_motion->velocity_z.v = (((0xD - action->action_timer)
                    << 0x11) + 0xFFE80000);
                effect_data->initial_value = 0xC000;
                effect_motion->velocity_x.v =
                    (((Resource10DirectionOffset *)(&directions[((u16) effect_data->facing
                    >> 7) & 0x1C]))->x << 0x11);
                effect_motion->velocity_y.v =
                    (((Resource10DirectionOffset *)(&directions[((u16) effect_data->facing
                    >> 7) & 0x1C]))->y << 0x11);
                random_value = rand();
                velocity_base = effect_motion->velocity_x.v + 0xFFFE0000;
                velocity_base += (random_value & 0x3FFF) << 4;
                effect_motion->velocity_x.v = velocity_base;
                random_value = rand();
                velocity_base = effect_motion->velocity_y.v + 0xFFFE0000;
                velocity_base += (random_value & 0x3FFF) << 4;
                effect_motion->velocity_y.v = velocity_base;
                random_value = rand();
                vertical_speed = effect_motion->velocity_z.v;
                vertical_speed += 0xFFF80000;
                vertical_speed += (random_value & 0x3FFF) << 6;
                effect_motion->velocity_z.v = vertical_speed;
                position[0] = ((u16)(effect_motion->x.w.i));
                position[1] = ((u16)(effect_motion->y.w.i));
                position[2] = ((u16)(effect_motion->z.w.i));
                effect_depth = RotTransPers(position_ptr, screen_pos, &projection_aux, &projection_flags);
                position[0] = motion->x.w.i;
                position[1] = motion->y.w.i;
                position[2] = motion->z.w.i;
                effect_sprite->depth_bias = (s16) ((effect_depth - RotTransPers(position_ptr,
                    screen_pos, &projection_aux, &projection_flags))
                    - (view_direction_depth_biases[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + effect_data->facing
                    + 0x100) >> 9) & 7] * 2));
            }
            next_count = spawn_count + 1;
            spawn_count = next_count;
        } while (next_count < 2);
    }
    return;

    case 3:
    if (sprite->flags & 0xE000) {
        spend_actor_mp(actor, 0x100);
        action->unk_8C.handler = &update_noise_behavior;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->action_flags = (u16) (actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
    }
    return;
    default:
        return;
    }
}
