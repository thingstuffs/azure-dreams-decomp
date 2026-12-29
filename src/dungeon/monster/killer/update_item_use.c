#include "shared/vec3s.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/monster/sentinel_sprite.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
#include "dungeon/effect/particle.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"

#include "engine/node/registration.h"

#include "dungeon/monster/killer.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/spell_ids.h"

/* Starts a targeted spell with two effect rows, keeps its child at the actor's position, and releases it
 * on completion. */
void update_killer_spell_cast(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    s16 combined_cast = SPELL_CAST_NORMAL;
    SentinelSpriteNode *afterimage = 0;
    ActorRecord *target;
    ActorAbility *ability;
    SpriteFrameState *effect_sprite;
    SVECTOR effect_origin;

    switch (actor->action_phase) {
    case ACTOR_SPELL_CAST:
        if (actor_data->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor_data->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor_data->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor_data->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor_data->creature.abilities[0];
                break;
            case TURN_ACTION_UNUSED:
            default:
                ability = 0;
                break;
            }
        } else {
            switch (actor_data->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor_data->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor_data->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor_data->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        }

        if (ability->id != SPELL_NONE) {
            u8 *animations;
            s32 direction;
            SpriteFrameState *target_sprite;

            actor->action_state_flags &= ~ACTION_SPELL_RELEASED;

            if (combined_cast != SPELL_CAST_NORMAL) {
                target = primary_actor_record;
                actor_data->creature.target = target;

                target_sprite = NODE_HEADER(target)->sprite;
                actor_data->creature.target_tile_x = target_sprite->tile_x;
                actor_data->creature.target_tile_y = target_sprite->tile_y;
            } else {
                if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                    target = actor_data->creature.target;
                    if (target != 0) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor_data->creature.target_tile_x = target_sprite->tile_x;
                        actor_data->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    target = scan_actor_along_heading(
                        actor_data,
                        sprite->tile_x,
                        sprite->tile_y,
                        actor_data->creature.facing,
                        SPELL_CAST_SCAN_TILES);
                    actor_data->creature.target = target;
                    actor_data->creature.target_tile_x = abs(actor_data->creature.target_tile_x);
                    actor_data->creature.target_tile_y = abs(actor_data->creature.target_tile_y);
                }
            }

            effect_origin.vx = motion->x.w.i;
            effect_origin.vy = motion->y.w.i;
            effect_origin.vz = motion->z.w.i;

            if (!(actor->action_state_flags & KILLER_AFTERIMAGE_MADE)) {
                afterimage = actor->tail.scratch.killer.effect =
                    (SentinelSpriteNode *)allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
                if (afterimage != 0) {
                    struct SpriteBundle **animation_resource;

                    register_node(&afterimage->header, project_sprite_chain);
                    afterimage->header.update_callback = advance_sprite_removing_on_sentinel;
                    *afterimage->header.position = *motion;
                    afterimage->body.removal_sentinel = SENTINEL_SPRITE_ACTIVE;
                    afterimage->body.facing = actor_data->creature.facing;
                    animation_resource = sprite->animation_resource;
                    effect_sprite = afterimage->header.sprite;

                    effect_sprite->scale_x = effect_sprite->scale_y = ONE;
                    effect_sprite->animation_resource = animation_resource;
                    effect_sprite->flags = sprite->flags;
                    effect_sprite->clut = sprite->clut;
                    effect_sprite->color.word = sprite->color.word;
                    effect_sprite->frameTable = killer_spell_effect_direction_frames;
                }
                actor->action_state_flags |= KILLER_AFTERIMAGE_MADE;
            }

            /* BUG: The use of the node here is not guarded as its setup above is. With the node pool exhausted, retail
             * reads through the null effect node here; the low 64 KB is mapped on the console, so the load does not
             * fault. */
            effect_sprite = actor->tail.scratch.killer.effect->header.sprite;
            animations = effect_sprite->frameTable;
            direction = VIEW_DIRECTION(actor_data->creature.facing);
            select_sprite_entry(effect_sprite, animations[direction], 0);
            if (create_actor_spell_effect(actor_data, ability, combined_cast,
                              &actor->action_state_flags) == 0) {
                return;
            }
            actor->action_state_flags &= ~KILLER_AFTERIMAGE_MADE;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            create_two_row_object_group(&effect_origin, (ability->id - 1) % 3);
            actor->action_phase++;
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor_data);
        actor_data->creature.pending_turn_updates--;
        actor->action_callback.handler = update_killer_behavior;
        actor_data->creature.target_tile_x = actor_data->creature.target_tile_y = 0;
        actor_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        actor->action_phase++;

    /* fallthrough */
    case ACTOR_SPELL_FINISH:
        if (actor->tail.scratch.killer.effect != 0) {
            afterimage = actor->tail.scratch.killer.effect;
            *afterimage->header.position = *motion;
        }
        if ((sprite->frame_index != 4 ||
             !(sprite->flags & SPRITE_ANIM_STEPPED)) &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        actor->action_state_flags |= ACTION_SPELL_RELEASED;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        if (actor->tail.scratch.killer.effect != 0) {
            afterimage->body.removal_sentinel = SENTINEL_SPRITE_REMOVE;
            actor->tail.scratch.killer.effect = 0;
        }
        SELECT_VIEW_FRAMES(sprite, killer_direction_frames, actor_data->creature.facing);
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        actor->action_callback.handler = update_killer_behavior;
        advance_status_timers(actor_data);
        if (actor_data->creature.pending_turn_updates > 0) {
            actor_data->creature.pending_turn_updates--;
        }
        actor_data->creature.target_tile_x = actor_data->creature.target_tile_y = 0;
        actor_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;

    default:
        return;
    }
}
