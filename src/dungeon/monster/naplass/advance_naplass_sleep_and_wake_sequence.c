#include "dungeon/monster/sentinel_sprite.h"
#include "dungeon/monster/action_continuations.h"
#include "dungeon/monster/action_entries.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "engine/graphics.h"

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
#include "records/Rec_D_80082E80.h"


s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/level.h"
#include "dungeon.h"
#include "dungeon/monster/naplass_frames.h"

#include "dungeon/actor/state.h"

#include "dungeon/monster/naplass/allocate_actor_effect_object.h"
#include "dungeon/monster/naplass.h"

/* Advances the actor effect sequence, updating directional animation and its attached effect. */
/* Animates status slot 1, processes MP and turn updates while active, and releases its linked sprite
 * before restoring movement. */
void advance_naplass_sleep_and_wake_sequence(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor_state) {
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
    case 0:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        sprite->frameTable = naplass_frame_set;
        select_sprite_entry(sprite, naplass_frame_set[VIEW_DIRECTION(actor_state->facing)], 0);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;
    case 1:
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            if (sprite_flags & SPRITE_ANIM_DONE) {
                sprite->flags = sprite_flags & ~SPRITE_ANIM_DONE;
                body->action_timer++;
                if ((s16)body->action_timer & 1) {
                    play_sound_if_enabled(0x51B);
                }
            }
        }
        if (g_dungeon_status.flags & 0x1000)
            return;
        if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) == 0) {
            sprite->frameTable = naplass_frame_set_5;
            select_sprite_entry(sprite, naplass_frame_set_5[VIEW_DIRECTION(actor_state->facing)], 0);
            if (sprite->flags & SPRITE_OFFSCREEN) {
                if (body->action_state_flags & 0x8000) {
                    g_dungeon_status.activity_counts.parts.pending_action_count++;
                    body->action_phase++;
                    return;
                }
                actor_state->flags1C &= ~ACTOR_ASLEEP;
                body->action_callback.handler = naplass_action_continuation_address;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }
        if (actor_state->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, transform, sprite, 0) != 0) {
                body->action_state_flags |= 0x8000;
                if (actor_state->mp == 0) {
                    if (g_dungeon_status.flags & 0x2008)
                        return;
                    advance_actor_pending_action(body, transform, sprite, actor_state);
                    return;
                }
                body->tail.scratch.naplass.saved_facing = ((actor_state->movement_facing
                    + 0x800) & 0xFFF);
                return;
            }
        }
        actor_flags = actor_state->flags14;
        if (!(actor_flags & 0x8000)) {
            actor_state->flags14 = (s32)(actor_flags | 0x8000);
            actor_state->hp_delta++;
            apply_clamped_actor_value_delta(actor_state);
        }
        if (has_pending_actor_or_turn_action(actor_state) != 0)
            return;
        action_flags = actor_state->flags1C;
        if (action_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, transform, sprite, actor_state);
            return;
        }
        if (action_flags & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, transform, sprite, actor_state);
            advance_clown_cd_cue_effect(body, transform, sprite, actor_state);
            return;
        }
        if (actor_state->pending_turn_updates == 0)
            return;
        if (has_pending_actor_or_turn_action(actor_state) != 0) {
            if (check_entity_relation(actor_state, NODE_BODY(primary_actor_record->previous_actor_header)) != 0)
                return;
        }
        update_actor_status_and_mp(actor_state);
        on_actor_status_updated(actor_state);
        if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) != 0) {
            player_sprite = &reference_tile_object;
            region_id = sprite->room_index;
            if (region_id == player_sprite->room_index && region_id >= 0) {
                if (!(generate_random_value() & 7)) {
                    clear_slots_of_type(actor_state, STATUS_SLEEP);
                }
            } else if (get_tile_chebyshev_distance(player_sprite, sprite) < 2) {
                if (!(generate_random_value() & 7)) {
                    clear_slots_of_type(actor_state, STATUS_SLEEP);
                }
            }
            if (body->action_state_flags & 0x8000) {
                clear_slots_of_type(actor_state, STATUS_SLEEP);
            }
        }
        if ((s16)get_entity_effect_value(actor_state, STATUS_SLEEP) != 0)
            return;
        sprite->frameTable = naplass_frame_set_5;
        select_sprite_entry(sprite, naplass_frame_set_5[VIEW_DIRECTION(actor_state->facing)], 0);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            if (!(body->action_state_flags & 0x8000)) {
                actor_state->flags1C &= ~ACTOR_ASLEEP;
                body->action_callback.handler = naplass_action_continuation_address;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;
    case 2:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        sprite->frameTable = naplass_wake_mid_direction_frames;
        select_sprite_entry(sprite, naplass_wake_mid_direction_frames[VIEW_DIRECTION(actor_state->facing)], 0);
        body->action_phase++;
        return;
    case 3:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        sprite->frameTable = naplass_wake_finish_direction_frames;
        select_sprite_entry(sprite, naplass_wake_finish_direction_frames[VIEW_DIRECTION(actor_state->facing)], 0);
        body->action_phase++;
        new_effect = allocate_list_node(0x112, &scene_object_list_anchor.next);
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
        effect_node->body.facing = actor_state->facing;
        sprite_data = sprite->animation_resource;
        effect_sprite->scale_x = effect_sprite->scale_y = 0x1000;
        effect_sprite->animation_resource = sprite_data;
        effect_sprite->flags = sprite->flags;
        effect_sprite->clut = sprite->clut;
        effect_sprite->color.word = (s32)sprite->color.word;
        effect_sprite->frameTable = naplass_wake_effect_direction_frames;
        select_sprite_entry(effect_sprite, naplass_wake_effect_direction_frames[VIEW_DIRECTION(actor_state->facing)], 0);
        return;
    case 4:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        active_effect = body->action_work.effect_node;
        if (active_effect != NULL) {
            active_effect->body.removal_sentinel = 0xFF;
            body->action_work.effect_node = NULL;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor_state->flags1C &= ~ACTOR_ASLEEP;
        effect_flags = body->action_state_flags;
        if (effect_flags & 0x8000) {
            body->action_state_flags = effect_flags & 0x7FFF;
            actor_state->facing = body->tail.scratch.naplass.saved_facing;
            actor_state->pending_turn_updates++;
            body->action_phase++;
            return;
        }
        body->action_callback.handler = naplass_action_continuation_address;
        return;
    case 5:
        begin_dragon_attack(body, transform, sprite, actor_state);
        return;
    }
}
