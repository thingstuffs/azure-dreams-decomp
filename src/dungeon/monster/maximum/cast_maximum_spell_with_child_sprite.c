#include "dungeon/monster/sentinel_sprite.h"
#include "dungeon/monster/dragon.h"
#include "sdk/libc.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/maximum_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "engine/cd.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"

/* Updates an actor action, its visual effect, and completion cleanup. */
/* Starts a targeted spell with a child sprite on frame 45, releases the child after animation, and
 * restores movement. */
void cast_maximum_spell_with_child_sprite(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 action_id;
    struct SpriteBundle **action_value;
    SpriteFrameState *target_sprite;
    s32 effect_anim;
    s16 use_player;
    u16 saved_pos[4];
    u16 sprite_flags;
    u16 sprite_angle;
    u8 *ability_id;
    s32 state;
    SpriteFrameState *effect_sprite;
    SentinelSpriteNode *new_effect;
    ActorRecord *target;
    SentinelSpriteNode *stored_effect;

    state = body->action_phase;
    use_player = 0;
    switch (state) {
    case ACTOR_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            action_id = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_id - 1) {
            case TURN_ACTION_COMBINED_3 - 1:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3 - 1:
                ability_id = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2 - 1:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2 - 1:
                ability_id = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1 - 1:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1 - 1:
                ability_id = &actor->abilities[0].id;
                break;
            default:
                ability_id = NULL;
                break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                ability_id = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                ability_id = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                ability_id = &actor->abilities[0].id;
                break;
            default:
                ability_id = NULL;
                break;
            }
        }
        if (*ability_id != 0) {
            body->action_state_flags &= 0xFF7F;
            if (use_player != 0) {
                target = primary_actor_record;
                actor->target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else if (item_action_definitions[*ability_id].kind == SPELL_AIM_TARGET) {
                target = actor->target;
                if (target != NULL) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->target_tile_x = target_sprite->tile_x;
                    actor->target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->target = scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y,
                    actor->facing, 0x10);
                actor->target_tile_x = abs(actor->target_tile_x);
                actor->target_tile_y = abs(actor->target_tile_y);
            }
            saved_pos[0] = ((u16)motion->x.w.i);
            saved_pos[1] = ((u16)motion->y.w.i);
            saved_pos[2] = ((u16)motion->z.w.i);
            if (create_actor_spell_effect(actor, ability_id, use_player, &body->action_state_flags) == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x703);
            body->action_phase++;
            new_effect = (SentinelSpriteNode *)allocate_list_node(0x112, &scene_object_list_anchor.next);
            body->action_work.effect_node = new_effect;
            if (new_effect == NULL) {
                return;
            }
            register_node(&new_effect->header, project_sprite_chain);
            new_effect->header.update_callback = effect_update_tag;
            new_effect->header.position->x.v = (s32) motion->x.v;
            new_effect->header.position->y.v = (s32) motion->y.v;
            new_effect->header.position->z.v = (s32) (motion->z.v + (-0x800000));
            new_effect->body.removal_sentinel = 0;
            effect_sprite = new_effect->header.sprite;
            new_effect->body.facing = actor->facing;
            action_value = sprite->animation_resource;
            effect_sprite->scale_x = effect_sprite->scale_y = 0x1000;
            effect_sprite->animation_resource = action_value;
            sprite_flags = sprite->flags;
            effect_anim = 0x2D;
            effect_sprite->flags = sprite_flags;
            sprite_angle = sprite->clut;
            effect_sprite -> tpage_abr = 0 ; effect_sprite -> flags = ( u16 ) ( sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS) ) ; effect_sprite -> clut = ( s16 ) ( sprite_angle - 0x80 ) ; effect_sprite -> color . word = (s32) sprite->color.word;
            select_sprite_entry(effect_sprite, effect_anim, 0);
            return;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            g_dungeon_status.active_actor = 0;
            primary_actor_record->action_data.halves.high--;
            advance_status_timers(actor);
            actor->pending_turn_updates--;
            body->action_callback.handler = dispatch_dragon_actions;
            actor->target_tile_x = actor->target_tile_y = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_SPELL_FINISH:
        stored_effect = body->action_work.effect_node;
        if (stored_effect != NULL) {
            new_effect = stored_effect;
            effect_sprite = new_effect->header.sprite;
            if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                new_effect->body.removal_sentinel = 0xFF;
                body->action_work.effect_node = NULL;
            }
        }
        if ((sprite->frame_index == 4 && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 3;
            body->action_state_flags |= 0x80;
        }
        body->action_timer--;
        if ((s16)body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != maximum_frame_set_4) {
            sprite->frameTable = maximum_frame_set_4;
            select_sprite_entry(sprite, maximum_frame_set_4[VIEW_DIRECTION(actor->facing)], 0);
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_dragon_actions;
        advance_status_timers(actor);
        if (actor->pending_turn_updates > 0) {
            actor->pending_turn_updates--;
        }
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
