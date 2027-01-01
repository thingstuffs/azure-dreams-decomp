#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/monster/noise/update_noise_attack.h"
#include "shared/actor_action_flags.h"
#include "dungeon/monster/noise/directional_attack_frames.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"

/* Runs Noise's attack: emits particle pairs and hits during the strike (off screen it hits at once), then spends 1
 * MP and gives control back. */
void update_noise_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR spawn_offset;
    SVECTOR position;
    s32 screen_xy[2];
    SignedPair16 steps[DIRECTION_COUNT] = {
        { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 }
    };
    s32 depth_cue;
    s32 projection_flags;
    ObjectNodeHeader *owner;
    s16 spawn_count;
    s32 effect_depth;
    u16 spawn_tick;
    u8 particle_group;
    SpriteFrameState *owner_sprite;
    ObjectPosition *effect_motion;
    SpriteFrameState *effect_sprite;
    NoiseAttackParticleBody *particle_body;
    ObjectNodeHeader *effect;

    owner = NODE_HEADER(body);
    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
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
        SELECT_VIEW_FRAMES(sprite, noise_attack_direction_frames, actor->creature.facing);

        body->action_timer = 0;
        body->action_phase++;
        return;

    case ACTOR_STAGED_ATTACK_STRIKE:
        if ((++body->action_timer == 17) || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 0;
            body->action_phase++;
        }
        if ((body->action_timer == 11) || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, noise_attack_followup_direction_frames, actor->creature.facing);
        }
        spawn_tick = body->action_timer;
        if (spawn_tick >= 9 && spawn_tick <= 13) {
            if ((s16)spawn_tick == 9) {
                play_sound_if_enabled(AUDIO_NOISE_ATTACK);
            }
            for (spawn_count = 0; spawn_count < 2; spawn_count++) {
                effect = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
                particle_body = NODE_BODY(effect);
                if (effect != NULL) {
                    particle_body->visual.ticks_remaining = 25;
                    particle_body->visual.secondary_ticks = 25;
                    effect->update_callback = damp_and_fade_effect_sprite;
                    particle_body->visual.reference_position = motion;
                    particle_body->visual.source_facing_angle = actor->creature.facing;
                    effect_sprite = effect->sprite;
                    *effect_sprite = *sprite;
                    effect_sprite->scale_x = effect_sprite->scale_y = 0;
                    effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b =
                        COLOR_NEUTRAL_LEVEL;
                    register_node(effect, project_sprite_chain);
                    particle_group = noise_particle_frames;
                    effect_sprite->frameTable = &noise_particle_frames;
                    select_sprite_entry(effect_sprite, particle_group, 0);
                    effect_motion = effect->position;
                    effect_motion->x.w.i = motion->x.w.i;
                    effect_motion->y.w.i = motion->y.w.i;
                    effect_motion->z.w.i = motion->z.w.i;
                    owner_sprite = owner->sprite;
                    if (get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &spawn_offset, 0) != NULL) {
                        effect_motion->x.w.i += spawn_offset.vx;
                        effect_motion->y.w.i += spawn_offset.vy;
                        effect_motion->z.w.i += spawn_offset.vz;
                    }
                    effect_motion->velocity_z.v = ((13 - body->action_timer) << 17) - 0x180000;
                    particle_body->initial_value = 0xC000;
                    effect_motion->velocity_x.v = steps[FACING_DIRECTION(particle_body->visual.source_facing_angle)].x
                                                  << 17;
                    effect_motion->velocity_y.v = steps[FACING_DIRECTION(particle_body->visual.source_facing_angle)].y
                                                  << 17;
                    effect_motion->velocity_x.v += ((rand() & 0x3FFF) << 4) - 0x20000;
                    effect_motion->velocity_y.v += ((rand() & 0x3FFF) << 4) - 0x20000;
                    effect_motion->velocity_z.v += ((rand() & 0x3FFF) << 6) - 0x80000;
                    position.vx = effect_motion->x.w.i;
                    position.vy = effect_motion->y.w.i;
                    position.vz = effect_motion->z.w.i;
                    effect_depth = RotTransPers(&position, screen_xy, &depth_cue, &projection_flags);
                    position.vx = motion->x.w.i;
                    position.vy = motion->y.w.i;
                    position.vz = motion->z.w.i;
                    effect_sprite->depth_bias =
                        (effect_depth - RotTransPers(&position, screen_xy, &depth_cue, &projection_flags)) -
                        (view_direction_depth_biases[VIEW_DIRECTION(particle_body->visual.source_facing_angle)] * 2);
                }
            }
        }
        return;

    case ACTOR_STAGED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = &update_noise_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}
