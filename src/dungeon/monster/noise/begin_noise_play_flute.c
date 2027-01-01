/* Noise's flute targets the actor ahead and tries to bind its magic after the visual effect. */
#include "shared/entity.h"
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"
#include "shared/actor_action_flags.h"
#include "dungeon/monster/noise/directional_attack_frames.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "engine/scene.h"

/* Starts Noise's flute once no action is pending. The actor on the tile ahead is the target. */
void begin_noise_play_flute(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = NOISE_STATE_PLAY_FLUTE;
            body->action_timer = 15;
            body->action_callback.handler = NULL;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, noise_play_flute_direction_frames, actor->creature.facing);
            sprite->flags |= SPRITE_ANIM_PAUSED;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            direction = FACING_DIRECTION(actor->creature.facing);
            actor->creature.target = find_eligible_actor_at_tile_and_height(
                actor,
                (sprite->tile_x + (u16)dir_step_x[direction]) & 0xFFFF,
                (sprite->tile_y + (u16)dir_step_y[direction]) & 0xFFFF,
                actor->creature.ground_height);
        }
    }
}

/* ActorRecord.action_phase of the action with the flute. */
enum NoiseFlutePhase {
    NOISE_FLUTE_WAIT = 0, /* wait for the ticks; off screen go on at once */
    NOISE_FLUTE_PLAY = 1, /* play the sound if on screen; create the effect sprite at the target or at Noise */
    NOISE_FLUTE_HOLD = 2, /* wait 45 ticks; off screen go on at once */
    NOISE_FLUTE_FINISH = 3, /* try to bind the magic of the target if there is one, spend MP, give control back */
};

/* The flute effect appears at the target or at Noise. After 45 ticks, or immediately off screen,
 * Noise tries to bind the target's magic if a target exists. The base cost is 4 MP either way. */
void update_noise_play_flute(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    SVECTOR delta;
    DepthProjectionWork projection;
    TimedActorVisualEffectBody *effect_body;
    SpriteFrameState *effect_sprite;
    ObjectPosition *anchor_pos;
    SpriteFrameState *owner_sprite;
    ObjectPosition *linked_position;
    ActorRecord *linked_body;
    ObjectNodeHeader *owner;
    s16 spawn_attempts;
    ObjectNodeHeader *effect_node;
    ObjectPosition *spawn_position;
    s32 anchor_depth;
    s32 effect_depth;
    u16 anchor_z;
    s32 first_frame;
    s32 sprite_flags;
    s32 coordinate;
    s32 direction_bias;

    owner = NODE_HEADER(body);
    switch (body->action_phase) {
    case NOISE_FLUTE_WAIT:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_timer--;
        if ((body->action_timer <= 0) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 0;
            body->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        return;
    case NOISE_FLUTE_PLAY:
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(AUDIO_MONSTER_ABILITY);
        }
        spawn_attempts = 0;
        do {
            effect_node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            effect_body = NODE_BODY(effect_node);
            if (effect_node == NULL) {
                continue;
            }
            effect_body->ticks_remaining = 45;
            effect_body->secondary_ticks = 45;
            effect_node->update_callback = update_effect_visuals_and_lifetime;
            linked_body = actor->creature.target;
            if (linked_body == NULL) {
                effect_body->reference_position = position;
                effect_body->use_linked_position = NOISE_ANCHOR_CASTER;
            } else {
                linked_position = NODE_HEADER(linked_body)->position;
                effect_body->use_linked_position = NOISE_ANCHOR_TARGET;
                effect_body->reference_position = linked_position;
            }
            effect_body->source_facing_angle = actor->creature.facing;
            effect_sprite = effect_node->sprite;
            anchor_pos = effect_body->reference_position;
            *effect_sprite = *sprite;
            sprite_flags = effect_sprite->flags;
            effect_sprite->scale_x = effect_sprite->scale_y = ONE / 4;
            effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            effect_sprite->tpage_abr = BLEND_ADD;
            effect_sprite->clut = -CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
            sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect_sprite->flags = sprite_flags;
            register_node(effect_node, project_sprite_chain);
            first_frame = noise_flute_effect_frames[0];
            effect_sprite->frameTable = noise_flute_effect_frames;
            select_sprite_entry(effect_sprite, first_frame, 0);
            spawn_position = effect_node->position;
            spawn_position->x.w.i = anchor_pos->x.w.i;
            spawn_position->y.w.i = anchor_pos->y.w.i;
            anchor_z = anchor_pos->z.w.i;
            spawn_position->z.w.i = anchor_z;
            if (actor->creature.target == NULL) {
                owner_sprite = owner->sprite;
                if (get_sprite_attachment_offset(owner_sprite->source,
                                                 owner_sprite, &delta, 0) != NULL) {
                    spawn_position->x.w.i += delta.vx;
                    spawn_position->y.w.i += delta.vy;
                    spawn_position->z.w.i += delta.vz;
                }
                projection.position.vx = spawn_position->x.w.i;
                projection.position.vy = spawn_position->y.w.i;
                projection.position.vz = spawn_position->z.w.i;
                effect_depth = RotTransPers(&projection.position, &projection.screen_xy,
                                            &projection.depth_cue, &projection.gte_flag);
                coordinate = ((u16)(anchor_pos->x.w.i));
                projection.position.vx = coordinate;
                coordinate = ((u16)(anchor_pos->y.w.i));
                projection.position.vy = coordinate;
                coordinate = ((u16)(anchor_pos->z.w.i));
                projection.position.vz = coordinate;
                anchor_depth = RotTransPers(&projection.position, &projection.screen_xy,
                                            &projection.depth_cue, &projection.gte_flag);
                direction_bias = view_direction_depth_biases[VIEW_DIRECTION(effect_body->source_facing_angle)];
                effect_sprite->depth_bias = effect_depth - anchor_depth - (direction_bias << 1);
                continue;
            }
            spawn_position->z.w.i = anchor_z - 30;
            effect_sprite->depth_bias = 4;

        } while (++spawn_attempts < 1);
        body->action_timer = 45;
        body->action_phase++;
        return;
    case NOISE_FLUTE_HOLD:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (sprite->frameTable != noise_direction_frames) {
                u8 *facing_frames;

                sprite->frameTable = noise_direction_frames;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                facing_frames = sprite->frameTable;
                select_sprite_entry(sprite, facing_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
            }
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer--;
            if (body->action_timer > 0) {
                return;
            }
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != noise_direction_frames) {
            u8 *facing_frames;

            sprite->frameTable = noise_direction_frames;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite, facing_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        }
        body->action_phase++;
        return;
    case NOISE_FLUTE_FINISH: {
        ActorRecord *target = actor->creature.target;
        if (target != NULL) {
            try_apply_magic_bind_scaled(actor, target);
        }
        spend_actor_mp(actor, MP_POINTS(4));
        body->action_callback.handler = update_noise_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    }
    }
}
