#include "dungeon/monster/sentinel_sprite.h"
#include "dungeon/monster/action_continuations.h"
#include "dungeon/monster/kewne.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "engine/graphics.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/monster/dragon/transition_effect.h"
struct SpriteFrameState;
#include "common.h"
#include "engine/node/registration.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"


#include "dungeon/player/object/action_state.h"
#include "dungeon/level.h"
#include "dungeon.h"
#include "dungeon/monster/naplass_frames.h"

#include "dungeon/actor/state.h"

#include "dungeon/monster/naplass/allocate_actor_effect_object.h"
#include "dungeon/monster/naplass.h"

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP. */
enum NaplassSleepPhase {
    NAPLASS_SLEEP_BEGIN = 0, /* wait for the end of the running frames */
    NAPLASS_SLEEP_WAIT = 1, /* wait asleep */
    NAPLASS_SLEEP_WAKE = 2, /* wait for the end of the first frames after the sleep */
    NAPLASS_SLEEP_GET_UP = 3, /* wait for the end of the next ones, then create the effect */
    NAPLASS_SLEEP_END = 4, /* wait for the end of the last ones, give control back or go on to STRIKE_BACK */
    NAPLASS_SLEEP_STRIKE_BACK = 5, /* start the attack after a hit in the sleep */
};

/* Naplass sleeps and gains 1 HP a turn. It wakes when the status ends, or by chance with the player near. Hit in its
 * sleep, it wakes and attacks. */
void update_naplass_sleep(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor_state) {
    s32 actor_flags;
    s32 action_flags;
    struct SpriteBundle **sprite_data;
    s8 region_id;
    u16 sprite_flags;
    u16 effect_flags;
    SpriteFrameState *effect_sprite;
    void *new_effect;
    SentinelSpriteNode *effect_node;
    ObjectPosition *effect_transform;
    SentinelSpriteNode *active_effect;
    SpriteFrameState *player_sprite;

    switch (body->action_phase) {
    default:
        return;
    case NAPLASS_SLEEP_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        SELECT_VIEW_FRAMES(sprite, naplass_sleep_direction_frames, actor_state->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;
    case NAPLASS_SLEEP_WAIT:
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            if (sprite_flags & SPRITE_ANIM_DONE) {
                sprite->flags = sprite_flags & ~SPRITE_ANIM_DONE;
                body->action_timer++;
                if (body->action_timer & 1) {
                    play_sound_if_enabled(0x51B);
                }
            }
        }
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE)
            return;
        if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, naplass_wake_start_direction_frames, actor_state->creature.facing);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                if (body->action_state_flags & NAPLASS_HIT_ASLEEP) {
                    g_dungeon_status.activity_counts.parts.pending_action_count++;
                    body->action_phase++;
                    return;
                }
                actor_state->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = dispatch_monster_actions_with_special;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }
        if (actor_state->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, transform, sprite, 0) != 0) {
                body->action_state_flags |= NAPLASS_HIT_ASLEEP;
                if (actor_state->creature.mp == 0) {
                    if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP))
                        return;
                    begin_actor_out_of_mp(body, transform, sprite, actor_state);
                    return;
                }
                body->tail.scratch.naplass.saved_facing = ((actor_state->creature.movement_facing
                    + ANGLE_HALF_TURN) & ANGLE_MASK);
                return;
            }
        }
        actor_flags = actor_state->creature.property_flags;
        if (!(actor_flags & ACTOR_ONCE_PER_TURN_DONE)) {
            actor_state->creature.property_flags = actor_flags | ACTOR_ONCE_PER_TURN_DONE;
            actor_state->creature.hp_delta++;
            apply_actor_hp_delta(actor_state);
        }
        if (has_pending_actor_or_turn_action(actor_state) != 0)
            return;
        action_flags = actor_state->creature.state_flags;
        if (action_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, transform, sprite, actor_state);
            return;
        }
        if (action_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, transform, sprite, actor_state);
            update_carried_monster(body, transform, sprite, actor_state);
            return;
        }
        if (actor_state->creature.pending_turn_updates == 0)
            return;
        if (has_pending_actor_or_turn_action(actor_state) != 0) {
            if (move_actor_after_in_turn_order(actor_state, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0)
                return;
        }
        update_actor_status_and_mp(actor_state);
        on_actor_status_updated(actor_state);
        if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) != 0) {
            player_sprite = &reference_tile_object;
            region_id = sprite->room_index;
            if (region_id == player_sprite->room_index && region_id >= 0) {
                if (!(generate_random_value() & 7)) {
                    end_actor_status_effects(actor_state, STATUS_SLEEP);
                }
            } else if (get_tile_chebyshev_distance(player_sprite, sprite) < 2) {
                if (!(generate_random_value() & 7)) {
                    end_actor_status_effects(actor_state, STATUS_SLEEP);
                }
            }
            if (body->action_state_flags & NAPLASS_HIT_ASLEEP) {
                end_actor_status_effects(actor_state, STATUS_SLEEP);
            }
        }
        if (get_entity_effect_value(&actor_state->creature, STATUS_SLEEP) != 0)
            return;
        SELECT_VIEW_FRAMES(sprite, naplass_wake_start_direction_frames, actor_state->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            if (!(body->action_state_flags & NAPLASS_HIT_ASLEEP)) {
                actor_state->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = dispatch_monster_actions_with_special;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;
    case NAPLASS_SLEEP_WAKE:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        SELECT_VIEW_FRAMES(sprite, naplass_wake_mid_direction_frames, actor_state->creature.facing);
        body->action_phase++;
        return;
    case NAPLASS_SLEEP_GET_UP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        SELECT_VIEW_FRAMES(sprite, naplass_wake_finish_direction_frames, actor_state->creature.facing);
        body->action_phase++;
        new_effect = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
        body->action_work.effect_node = new_effect;
        /* BYTES: The action register is reused for the effect node after allocation. */
        body = new_effect;
        effect_node = new_effect;
        if (body == NULL)
            return;
        register_node(&effect_node->header, project_sprite_chain);
        effect_transform = effect_node->header.position;
        effect_node->header.update_callback = effect_update_tag;
        *effect_transform = *transform;
        effect_node->body.removal_sentinel = 0;
        effect_sprite = effect_node->header.sprite;
        effect_node->body.facing = actor_state->creature.facing;
        sprite_data = sprite->animation_resource;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->animation_resource = sprite_data;
        effect_sprite->flags = sprite->flags;
        effect_sprite->clut = sprite->clut;
        effect_sprite->color.word = sprite->color.word;
        SELECT_VIEW_FRAMES(effect_sprite, naplass_wake_effect_direction_frames, actor_state->creature.facing);
        return;
    case NAPLASS_SLEEP_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        active_effect = body->action_work.effect_node;
        if (active_effect != NULL) {
            active_effect->body.removal_sentinel = 0xFF;
            body->action_work.effect_node = NULL;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor_state->creature.state_flags &= ~ACTOR_ASLEEP;
        effect_flags = body->action_state_flags;
        if (effect_flags & NAPLASS_HIT_ASLEEP) {
            body->action_state_flags = effect_flags & ~NAPLASS_HIT_ASLEEP;
            actor_state->creature.facing = body->tail.scratch.naplass.saved_facing;
            actor_state->creature.pending_turn_updates++;
            body->action_phase++;
            return;
        }
        body->action_callback.handler = dispatch_monster_actions_with_special;
        return;
    case NAPLASS_SLEEP_STRIKE_BACK:
        begin_monster_attack(body, transform, sprite, actor_state);
        return;
    }
}
