#include "shared/vec3s.h"
#include "shared/entity.h"
#include "dungeon/monster/action_continuations.h"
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


typedef struct S_func_80FDD1A0_1 {
    u8 pad_00[0x8C];
    ActorActionHandler unk_8C;
    u8 pad_90[0x08];
    u16 unk_98;
    u8 pad_9A[0x01];
    u8 unk_9B;
    u8 pad_9C[0x0A];
    u16 unk_A6;
    SentinelSpriteNode *unk_A8;
} S_func_80FDD1A0_1;

typedef struct S_func_80FDD1A0_2 {
    u8 pad_00[0x04];
    s8 unk_04;
    u8 pad_05[0x07];
    s32 unk_0C;
    u8 pad_10[0x02];
    u16 unk_12;
    u16 unk_14;
    u8 pad_16[0x06];
    u16 unk_1C;
    u16 unk_1E;
    u8 pad_20[0x04];
    u8 unk_24;
    u8 unk_25;
    u8 pad_26[0x02];
    s32 unk_28;
    u8 *unk_2C;
} S_func_80FDD1A0_2;


#include "engine/node/registration.h"

#include "dungeon/monster/killer.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_action_flags.h"

/* Updates item use, its visual effect, and the actor's return to idle. */
/* Starts a targeted spell with two effect rows, keeps its child at the actor's position, and releases it
 * on completion. */
void update_item_use(S_func_80FDD1A0_1 *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    s16 use_player = 0;
    SentinelSpriteNode *effect = 0;
    ActorRecord *target;
    u8 *item_slot;
    SpriteFrameState *effect_sprite;
    Vec3s sound_pos;
    u8 phase;
    u32 kind_index;

    phase = actor->unk_9B;
    switch (phase) {
    case 0:
        if (actor_data->flags1C & ACTOR_PLAYER_SIDE) {
            kind_index = (actor_data->action_flags & ACTOR_ACTION_CODE_MASK) - 1;
            switch (kind_index) {
            case 6:
                use_player = 1;
            /* fallthrough */
            case 2:
                item_slot = &actor_data->abilities[2].id;
                break;
            case 5:
                use_player = 1;
            /* fallthrough */
            case 1:
                item_slot = &actor_data->abilities[1].id;
                break;
            case 4:
                use_player = 1;
            /* fallthrough */
            case 0:
                item_slot = &actor_data->abilities[0].id;
                break;
            case 3:
            default:
                item_slot = 0;
                break;
            }
        } else {
            s32 action_kind = actor_data->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_kind) {
            case 3:
                item_slot = &actor_data->abilities[2].id;
                break;
            case 2:
                item_slot = &actor_data->abilities[1].id;
                break;
            case 1:
                item_slot = &actor_data->abilities[0].id;
                break;
            default:
                item_slot = 0;
                break;
            }
        }

        if (*item_slot != 0) {
            s16 player_target;
            u8 *animations;
            s32 direction;
            SentinelSpriteNode *effect_node;

            actor->unk_98 &= 0xFF7F;

            player_target = use_player;
            if (player_target != 0) {
                SpriteFrameState *item_id;

                target = primary_actor_record;
                actor_data->target = target;

                item_id = NODE_HEADER(target)->sprite;
                actor_data->target_tile_x = item_id->tile_x;
                actor_data->target_tile_y = item_id->tile_y;
            } else {
                S_func_80FDD1A0_2 *item_id;

                item_id = (S_func_80FDD1A0_2 *)(*item_slot);
                if (item_action_definitions[((u8)item_id)].kind == 2) {
                    target = actor_data->target;
                    if (target != 0) {
                        item_id = NODE_HEADER(target)->sprite;
                        actor_data->target_tile_x = item_id->unk_24;
                        actor_data->target_tile_y = item_id->unk_25;
                    }
                } else {
                    s32 target_x;
                    s32 abs_x;
                    s32 abs_y;
                    s32 target_y;

                    target = scan_actor_along_heading(
                        actor_data,
                        sprite->tile_x,
                        sprite->tile_y,
                        actor_data->facing,
                        0x10);
                    actor_data->target = target;
                    abs_x = abs(actor_data->target_tile_x);
                    abs_y = abs(actor_data->target_tile_y);
                    actor_data->target_tile_x = abs_x;
                    actor_data->target_tile_y = abs_y;
                }
            }

            sound_pos.x = motion->x.w.i;
            sound_pos.y = motion->y.w.i;
            sound_pos.z = motion->z.w.i;

            if (!(actor->unk_98 & 0x2000)) {
                SentinelSpriteNode *new_effect;

                new_effect = (SentinelSpriteNode *)allocate_list_node(0x112, &scene_object_list_anchor.next);
                actor->unk_A8 = new_effect;
                effect = new_effect;
                if (effect != 0) {
                    s32 sprite_link;
                    s32 sprite_flags;
                    ObjectPosition *effect_motion;

                    register_node(&effect->header, project_sprite_chain);
                    effect->header.update_callback = effect_update_tag;
                    effect_motion = effect->header.position;
                    *effect_motion = *motion;
                    effect->body.removal_sentinel = 0;
                    effect->body.facing = actor_data->facing;
                    sprite_flags = sprite->animation_resource;
                    effect_sprite = effect->header.sprite;

                    effect_sprite->scale_y = 0x1000;
                    effect_sprite->scale_x = 0x1000;
                    effect_sprite->animation_resource = sprite_flags;
                    effect_sprite->flags = sprite->flags;
                    effect_sprite->clut = sprite->clut;
                    sprite_link = sprite->color.word;

                    effect_sprite->frameTable = killer_item_use_direction_frames;
                    effect_sprite->color.word = sprite_link;
                }
                actor->unk_98 |= 0x2000;
            }

            effect_node = actor->unk_A8;
            /* BUG: The allocation above is not checked. With the node pool exhausted, retail reads through the null effect node
             * here; the low 64 KB is mapped on the console, so the load does not fault. */
            effect_sprite = effect_node->header.sprite;
            animations = effect_sprite->frameTable;
            direction = VIEW_DIRECTION(actor_data->facing);
            select_sprite_entry(effect_sprite, animations[direction], 0);
            if (create_actor_spell_effect(actor_data, item_slot, use_player,
                              &actor->unk_98) == 0) {
                return;
            }
            actor->unk_98 &= 0xDFFF;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x703);
            create_two_row_object_group(&sound_pos, (*item_slot - 1) % 3);
            actor->unk_9B++;
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->unk_A4.halves.high--;
        advance_status_timers(actor_data);
        actor_data->pending_turn_updates--;
        actor->unk_8C = killer_action_resume_address;
        actor_data->target_tile_y = 0;
        actor_data->target_tile_x = 0;
        actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case 1:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        actor->unk_9B++;
                        /* fallthrough */

    case 2:
        if (actor->unk_A8 != 0) {
            effect = actor->unk_A8;
            *effect->header.position = *motion;
        }
        if ((sprite->frame_index != 4 ||
             !(sprite->flags & SPRITE_ANIM_STEPPED)) &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        actor->unk_98 |= 0x80;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        if (actor->unk_A8 != 0) {
            effect->body.removal_sentinel = 0xFF;
            actor->unk_A8 = 0;
        }
        sprite->frameTable = killer_direction_frames;
        select_sprite_entry(
            sprite,
            killer_direction_frames[VIEW_DIRECTION(actor_data->facing)],
            0);
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if ((g_dungeon_status.active_actor) != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        actor->unk_8C = killer_action_resume_address;
        advance_status_timers(actor_data);
        if (actor_data->pending_turn_updates > 0) {
            actor_data->pending_turn_updates--;
        }
        actor_data->target_tile_y = 0;
        actor_data->target_tile_x = 0;
        actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;

    default:
        return;
    }
}
