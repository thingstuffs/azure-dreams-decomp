#include "dungeon/monster/sentinel_sprite.h"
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
#include "m2c_compat.h"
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

/* Sparse views for fields not covered by the existing record types. */

typedef struct S_801728B4_0 {
    u8 pad_00[0x8C];
    s32 * unk_8C;
    u8 pad_90[0x6];
    u16 unk_96;
    u16 unk_98;
    u8 pad_9A[0x1];
    u8 unk_9B;
    u8 pad_9C[0x4];
    SentinelSpriteNode *unk_A0;
} S_801728B4_0;   /* arg0 in cast_maximum_spell_with_child_sprite */


extern u8 effect_update_tag[];
void dispatch_dragon_actions(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);

/* Updates an actor action, its visual effect, and completion cleanup. */
/* Starts a targeted spell with a child sprite on frame 45, releases the child after animation, and
 * restores movement. */
void cast_maximum_spell_with_child_sprite(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *action) {
    s32 action_id;
    s32 action_value;
    SpriteFrameState *target_sprite;
    s32 effect_anim;
    s16 use_player;
    u16 saved_pos[4];
    u16 sprite_flags;
    u16 ticks_left;
    u16 sprite_angle;
    u8 *ability_id;
    s32 state;
    SpriteFrameState *effect_sprite;
    SentinelSpriteNode *new_effect;
    ActorRecord *target;
    SentinelSpriteNode *stored_effect;

    state = actor->action_phase;
    use_player = 0;
    switch (state) {
    case 0:
        if (action->flags1C & ACTOR_PLAYER_SIDE) {
            action_id = action->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_id - 1) {
            case 6:
                use_player = 1;
            case 2:
                ability_id = &action->abilities[2].id;
                break;
            case 5:
                use_player = 1;
            case 1:
                ability_id = &action->abilities[1].id;
                break;
            case 4:
                use_player = 1;
            case 0:
                ability_id = &action->abilities[0].id;
                break;
            default:
                ability_id = NULL;
                break;
            }
        } else {
            switch (action->action_flags & ACTOR_ACTION_CODE_MASK) {
            case 3:
                ability_id = &action->abilities[2].id;
                break;
            case 2:
                ability_id = &action->abilities[1].id;
                break;
            case 1:
                ability_id = &action->abilities[0].id;
                break;
            default:
                ability_id = NULL;
                break;
            }
        }
        if (*ability_id != 0) {
            actor->action_state_flags = (u16) (actor->action_state_flags & 0xFF7F);
            if (use_player != 0) {
                target = primary_actor_record;
                action->target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                action->target_tile_x = (s8) target_sprite->tile_x;
                action->target_tile_y = (s8) target_sprite->tile_y;
            } else if (item_action_definitions[*ability_id].kind == 2) {
                target = action->target;
                if (target != NULL) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    action->target_tile_x = (s8) target_sprite->tile_x;
                    action->target_tile_y = (s8) target_sprite->tile_y;
                }
            } else {
                action->target = scan_actor_along_heading(action, sprite->tile_x, sprite->tile_y,
                    action->facing, 0x10);
                action->target_tile_x = abs(action->target_tile_x);
                action->target_tile_y = abs(action->target_tile_y);
            }
            saved_pos[0] = ((u16)motion->x.w.i);
            saved_pos[1] = ((u16)motion->y.w.i);
            saved_pos[2] = ((u16)motion->z.w.i);
            if (create_actor_spell_effect(action, ability_id, use_player, &actor->action_state_flags) == 0) {
                return;
            }
            sprite->flags = (u16) (sprite->flags & 0xF7FF);
            play_sound_if_enabled(0x703);
            actor->action_phase = (u8) (actor->action_phase + 1);
            new_effect = (SentinelSpriteNode *)allocate_list_node(0x112, &scene_object_list_anchor.next);
            ((S_801728B4_0 *)actor)->unk_A0 = new_effect;
            if (new_effect == NULL) {
                return;
            }
            register_node(&new_effect->header, project_sprite_chain);
            new_effect->header.update_callback = effect_update_tag;
            new_effect->header.position->x.v = (s32) motion->x.v;
            new_effect->header.position->y.v = (s32) motion->y.v;
            new_effect->header.position->z.v = (s32) (motion->z.v + 0xFF800000);
            new_effect->body.removal_sentinel = 0;
            effect_sprite = new_effect->header.sprite;
            new_effect->body.facing = action->facing;
            action_value = sprite->animation_resource;
            effect_sprite->scale_y = 0x1000;
            effect_sprite->scale_x = 0x1000;
            effect_sprite->animation_resource = action_value;
            sprite_flags = sprite->flags;
            effect_anim = 0x2D;
            effect_sprite->flags = sprite_flags;
            sprite_angle = sprite->clut;
            effect_sprite -> tpage_abr = 0 ; effect_sprite -> flags = ( u16 ) ( sprite_flags | 0xC ) ; effect_sprite -> clut = ( s16 ) ( sprite_angle - 0x80 ) ; effect_sprite -> color . word = (s32) sprite->color.word;
            select_sprite_entry(effect_sprite, effect_anim, 0);
            return;
        } else {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            g_dungeon_status.active_actor = 0;
            primary_actor_record->unk_A4.halves.high = (u16) (primary_actor_record->unk_A4.halves.high - 1);
            advance_status_timers(action);
            action->pending_turn_updates = action->pending_turn_updates - 1;
            actor->unk_8C.address = &dispatch_dragon_actions;
            action->target_tile_y = 0;
            action->target_tile_x = 0;
            action->action_flags = (u16) (action->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
            return;
        }
    case 1:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags = (u16) (sprite->flags | 0x800);
            return;
        }
        sprite->flags = (u16) (sprite->flags & 0xF7FF);
        actor->action_phase = (u8) (actor->action_phase + 1);
    case 2:
        stored_effect = ((S_801728B4_0 *)actor)->unk_A0;
        if (stored_effect != NULL) {
            new_effect = stored_effect;
            effect_sprite = new_effect->header.sprite;
            if (effect_sprite->flags & 0xE000) {
                new_effect->body.removal_sentinel = 0xFF;
                ((S_801728B4_0 *)actor)->unk_A0 = NULL;
            }
        }
        if ((sprite->frame_index == 4 && (sprite->flags & 0x1000)) ||
            (sprite->flags & 0xE000)) {
            sprite->flags = (u16) (sprite->flags | 0x800);
            actor->action_timer = 3U;
            actor->action_state_flags = (u16) (actor->action_state_flags | 0x80);
        }
        ticks_left = actor->action_timer - 1;
        actor->action_timer = ticks_left;
        if ((ticks_left << 0x10) <= 0) {
            actor->action_timer = 0U;
            sprite->flags = (u16) (sprite->flags & 0xF7FF);
        }
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != &maximum_frame_set_4) {
            sprite->frameTable = maximum_frame_set_4;
            select_sprite_entry(sprite, maximum_frame_set_4[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + action->facing + 0x100) >> 9) & 7], 0);
        }
        if ((g_dungeon_status.active_actor) != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count - 1);
        sprite->flags = (u16) (sprite->flags & 0xF7FF);
        actor->unk_8C.address = &dispatch_dragon_actions;
        advance_status_timers(action);
        if (action->pending_turn_updates > 0) {
            action->pending_turn_updates = action->pending_turn_updates - 1;
        }
        action->target_tile_y = 0;
        action->target_tile_x = 0;
        action->action_flags = (u16) (action->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
