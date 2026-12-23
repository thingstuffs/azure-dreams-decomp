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

/* Sparse views for fields not covered by the existing record types. */

#include "dungeon/monster/glacier.h"

#include "dungeon/item.h"
#include "dungeon/monster/saber.h"
#include "dungeon/system.h"
#include "dungeon/monster/glacier/direction_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"




/* Advances the selected item's action, visual effect, and cleanup states. */
/* Starts a targeted spell with an attached copied sprite, waits for its animation, then recenters and
 * updates status. */
void advance_glacier_spell_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    SVECTOR position_delta;
    s16 is_special;
    void *active;
    SpriteFrameState *target_sprite;
    u32 linked;
    u8 linked_y;
    u8 *selection;
    ObjectNodeHeader *owner_object;
    ActorRecord *inner_active_actor;
    ObjectNodeHeader *effect_object;

    is_special = 0;
    owner_object = NODE_HEADER(body);
    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                selection = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                selection = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                selection = &actor->abilities[0].id;
                break;
            default:
                selection = 0;
                break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                selection = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                selection = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                selection = &actor->abilities[0].id;
                break;
            default:
                selection = 0;
                break;
            }
        }

        if (*selection != 0) {
            s32 use_special;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            use_special = is_special;

            if (use_special != 0) {
                active = primary_actor_record;
                (actor->target) = active;
                target_sprite = NODE_HEADER(active)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else {
                linked = item_action_definitions[*selection].kind;
                if (linked == 2) {
                    active = actor->target;
                    if (active != 0) {
                        target_sprite = NODE_HEADER(active)->sprite;
                        actor->target_tile_x = target_sprite->tile_x;
                        actor->target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 target_x;
                    s32 target_y;

                    actor->target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->facing, 0x10);
                    target_x = abs(actor->target_tile_x);
                    target_y = abs(actor->target_tile_y);
                    actor->target_tile_x = target_x;
                    actor->target_tile_y = target_y;
                }
            }

            if (create_actor_spell_effect(actor, selection, is_special, &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 10;
            body->action_phase++;
            play_sound_if_enabled(0x703);
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        inner_active_actor = primary_actor_record;
        g_dungeon_status.active_actor = 0;
        (inner_active_actor->action_data.halves.high)--;
        advance_status_timers(actor);
        (actor->pending_turn_updates)--;
        body->action_callback.handler = update_glacier_actor_behavior;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_timer = 10;
        body->action_phase++;

        effect_object = allocate_list_node(0x112, &scene_object_list_anchor.next);
        if (effect_object != 0) {
            SelectedItemActionEffectBody *effect_state;
            SpriteFrameState *effect_sprite;
            ObjectPosition *effect_position;
            SpriteFrameState *owner_sprite;
            u8 animation_id;

            effect_state = NODE_BODY(effect_object);
            effect_state->ticks_remaining = 0xF;
            effect_object->update_callback = &update_relative_depth_and_expire;
            effect_state->reference_position = position;
            effect_state->facing = actor->facing;
            effect_sprite = effect_object->sprite;
            *effect_sprite = *sprite;
            effect_sprite->scale_x = effect_sprite->scale_y = ONE;
            effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            register_node(effect_object, project_sprite_chain);
            animation_id = glacier_spell_effect_frames[0];
            effect_sprite->frameTable = glacier_spell_effect_frames;
            select_sprite_entry(effect_sprite, animation_id, 0);
            effect_sprite->tpage_abr = BLEND_ADD;
            effect_sprite->clut = 0xFF80;
            effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            owner_sprite = owner_object->sprite;
            effect_position = effect_object->position;
            if (resolve_record_orientation_or_fallback(owner_sprite->source, owner_sprite, &position_delta, 0) != 0) {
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
            body->action_timer = 0x14;
        }

        if (g_dungeon_status.active_actor == 0) {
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
            sprite->frameTable = glacier_direction_frames;
            select_sprite_entry(sprite, glacier_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_glacier_actor_behavior;
        advance_status_timers(actor);
        actor->target_tile_x = actor->target_tile_y = 0;
        (actor->pending_turn_updates)--;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
