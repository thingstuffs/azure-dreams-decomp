#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/monster/noise/advance_action_and_spawn_random_effects.h"
#include "shared/actor_action_flags.h"
#include "dungeon/monster/noise/directional_attack_frames.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/blume.h"
#include "dungeon/effect/screen.h"

/* Advance the action animation and spawn pairs of effects with randomized velocities. */
/* Times Noise's attack, emits particle pairs on ticks 9-13, resolves damage at tick 11, and spends MP on
 * completion. */
void advance_action_and_spawn_random_effects(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR spawn_offset;
    SVECTOR position;
    s32 screen_xy[2];
    PackedDirectionOffsets steps;
    s32 projection_aux;
    s32 projection_flags;
    ObjectNodeHeader *owner;
    s16 spawn_count;
    s32 effect_depth;
    u16 spawn_tick;
    u8 animation;
    SpriteFrameState *owner_sprite;
    ObjectPosition *effect_motion;
    SpriteFrameState *effect_sprite;
    NoiseAttackParticleBody *effect_data;
    ObjectNodeHeader *effect;

    steps = noise_attack_direction_steps;
    owner = NODE_HEADER(body);
    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_START:
        if ((++body->action_timer != 4) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, noise_frame_set_1, actor->facing);

        body->action_timer = 0;
        body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_STRIKE:
        if ((++body->action_timer == 0x11) || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 0;
            body->action_phase++;
        }
        if ((body->action_timer == 0xB) || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        }
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, noise_attack_followup_direction_frames, actor->facing);
        }
        spawn_tick = body->action_timer;
        if (spawn_tick >= 9 && spawn_tick <= 13) {
            if ((s16) spawn_tick == 9) {
                play_sound_if_enabled(0x810);
            }
            for (spawn_count = 0; spawn_count < 2; spawn_count++) {
                effect = allocate_list_node(0x112, &scene_object_list_anchor.next);
                effect_data = NODE_BODY(effect);
                if (effect != NULL) {
                    effect_data->remaining = 0x19;
                    effect_data->initial_count = 0x19;
                    /* This address holds damp_and_fade_effect_sprite in the Noise overlay. */
                    effect->update_callback = (void (*)())project_sprite_entries_to_quads;
                    effect_data->anchor = motion;
                    effect_data->facing = actor->facing;
                    effect_sprite = effect->sprite;
                    *effect_sprite = *sprite;
                    effect_sprite->scale_x = effect_sprite->scale_y = 0;
                    effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b =
                        COLOR_NEUTRAL_LEVEL;
                    register_node(effect, project_sprite_chain);
                    animation = noise_particle_frames;
                    effect_sprite->frameTable = &noise_particle_frames;
                    select_sprite_entry(effect_sprite, animation, 0);
                    effect_motion = effect->position;
                    effect_motion->x.w.i = motion->x.w.i;
                    effect_motion->y.w.i = motion->y.w.i;
                    effect_motion->z.w.i = motion->z.w.i;
                    owner_sprite = owner->sprite;
                    if (resolve_record_orientation_or_fallback(owner_sprite->source, owner_sprite, &spawn_offset, 0) != 0) {
                        effect_motion->x.w.i += spawn_offset.vx;
                        effect_motion->y.w.i += spawn_offset.vy;
                        effect_motion->z.w.i += spawn_offset.vz;
                    }
                    effect_motion->velocity_z.v = ((0xD - body->action_timer) << 17) - 0x180000;
                    effect_data->initial_value = 0xC000;
                    effect_motion->velocity_x.v = steps.pair[(effect_data->facing >> 9) & 7].x << 17;
                    effect_motion->velocity_y.v = steps.pair[(effect_data->facing >> 9) & 7].y << 17;
                    effect_motion->velocity_x.v += ((rand() & 0x3FFF) << 4) - 0x20000;
                    effect_motion->velocity_y.v += ((rand() & 0x3FFF) << 4) - 0x20000;
                    effect_motion->velocity_z.v += ((rand() & 0x3FFF) << 6) - 0x80000;
                    position.vx = effect_motion->x.w.i;
                    position.vy = effect_motion->y.w.i;
                    position.vz = effect_motion->z.w.i;
                    effect_depth = RotTransPers(&position, screen_xy, &projection_aux, &projection_flags);
                    position.vx = motion->x.w.i;
                    position.vy = motion->y.w.i;
                    position.vz = motion->z.w.i;
                    effect_sprite->depth_bias = (effect_depth - RotTransPers(&position,
                        screen_xy, &projection_aux, &projection_flags))
                        - (view_direction_depth_biases[VIEW_DIRECTION(effect_data->facing)] * 2);
                }
            }
        }
        return;

    case ACTOR_STAGED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = &update_noise_behavior;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}
