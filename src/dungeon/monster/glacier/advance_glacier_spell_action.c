#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/scene.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"

/* Glacier uses the shared spell effect record for its lifetime, facing and reference position. */

#include "dungeon/monster/glacier.h"

#include "dungeon/item.h"
#include "dungeon/monster/saber.h"
#include "dungeon/system.h"
#include "dungeon/monster/glacier/direction_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/spell_ids.h"

static __inline__ void start_glacier_spell_effect(SpriteFrameState *sprite) {
    u8 frame_group = glacier_spell_effect_frames[0];

    sprite->frameTable = glacier_spell_effect_frames;
    select_sprite_entry(sprite, frame_group, 0);
    sprite->tpage_abr = BLEND_ADD;
    sprite->clut = -CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
}

/* Runs Glacier's spell: casts the chosen ability with an added effect, then puts Glacier back on its tile and ends
 * the action. */
void update_glacier_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    SVECTOR position_delta;
    s16 is_combined;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    u32 spell_aim;
    ActorAbility *ability;
    ObjectNodeHeader *owner_object;
    ObjectNodeHeader *effect_object;

    is_combined = SPELL_CAST_NORMAL;
    owner_object = NODE_HEADER(body);
    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_combined = SPELL_CAST_COMBINED;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_combined = SPELL_CAST_COMBINED;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_combined = SPELL_CAST_COMBINED;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        } else {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        }

        if (ability->id != SPELL_NONE) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            if (is_combined != SPELL_CAST_NORMAL) {
                target = primary_actor_record;
                (actor->creature.target) = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                spell_aim = spell_definitions[ability->id].aim;
                if (spell_aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != NULL) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 target_x;
                    s32 target_y;

                    actor->creature.target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    target_x = abs(actor->creature.target_tile_x);
                    target_y = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = target_x;
                    actor->creature.target_tile_y = target_y;
                }
            }

            if (create_actor_spell_effect(actor, ability, is_combined, &body->action_state_flags) == NULL) {
                return;
            }
            body->action_timer = 10;
            body->action_phase++;
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        g_dungeon_status.active_actor = NULL;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        (actor->creature.pending_turn_updates)--;
        body->action_callback.handler = update_glacier_turn;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_timer = 10;
        body->action_phase++;

        effect_object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
        if (effect_object != NULL) {
            TimedActorVisualEffectBody *effect_state;
            SpriteFrameState *effect_sprite;
            ObjectPosition *effect_position;
            SpriteFrameState *owner_sprite;

            effect_state = NODE_BODY(effect_object);
            effect_state->ticks_remaining = 15;
            effect_object->update_callback = &update_timed_effect_depth_against_owner;
            effect_state->reference_position = position;
            effect_state->source_facing_angle = actor->creature.facing;
            effect_sprite = effect_object->sprite;
            *effect_sprite = *sprite;
            effect_sprite->scale_x = effect_sprite->scale_y = ONE;
            effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            register_node(effect_object, project_sprite_chain);
            start_glacier_spell_effect(effect_sprite);

            owner_sprite = owner_object->sprite;
            effect_position = effect_object->position;
            if (get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &position_delta,
                                             GLACIER_SPELL_ATTACHMENT) != NULL) {
                effect_position->x.w.i = position->x.w.i;
                effect_position->y.w.i = position->y.w.i;
                effect_position->z.w.i = position->z.w.i;
                effect_position->x.w.i += position_delta.vx;
                effect_position->y.w.i += position_delta.vy;
                effect_position->z.w.i += position_delta.vz;
            }
        }

    /* fallthrough */
    case ACTOR_HELD_SPELL_RELEASE:
        body->action_timer--;
        if (body->action_timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        body->action_phase++;
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if ((sprite->frame_index == 2 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 20;
        }

        if (g_dungeon_status.active_actor == NULL) {
            body->action_timer = 0;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != glacier_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, glacier_direction_frames, actor->creature.facing);
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_glacier_turn;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        (actor->creature.pending_turn_updates)--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
