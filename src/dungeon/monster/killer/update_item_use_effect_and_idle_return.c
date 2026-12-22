#include "shared/vec3s.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/node/allocation.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/cd.h"
#include "dungeon/monster/killer.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"


#include "sdk/abs.h"
#include "dungeon/monster/killer_frames.h"



typedef struct ActionState {
    u8 pad_00[0x8C];
    ActorActionHandler handler;
    u8 pad_90[0x08];
    u16 flags;
    u8 pad_9A[0x01];
    u8 phase;
    u8 pad_9C[0x0A];
    u16 actionsLeft;
    struct EffectObject *effect;
} ActionState;

typedef struct CreatureState {
    u8 pad_00[0x08];
    u8 item1;
    u8 pad_09[0x02];
    u8 item2;
    u8 pad_0C[0x02];
    u8 item3;
    u8 pad_0F[0x0D];
    u32 flags;
    u8 pad_20[0x0A];
    s16 facing;
    u8 pad_2C[0x1A];
    u16 action;
    u8 pad_48[0x18];
    void *target;
    u8 pad_64[0x09];
    u8 actionsLeft;
    u8 pad_6E[0x04];
    s8 targetX;
    s8 targetY;
} CreatureState;

typedef struct EffectObject {
    ObjectNodeHeader header;
    u8 pad_20[0x2A];
    u16 facing;
    u8 pad_4C[0x6F];
    u8 phase;
} EffectObject;


#include "engine/node/registration.h"
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/effect/particle.h"

#include "dungeon/monster/sentinel_sprite.h"
#include "dungeon/data.h"

/* Updates item use, its visual effect, and the actor's return to idle. */
void update_item_use_effect_and_idle_return(ActionState *actor, ObjectPosition *motion, SpriteFrameState *sprite, CreatureState *actor_data)
{
    s16 use_player = 0;
    EffectObject *effect = 0;
    void *target;
    u8 *item_slot;
    SpriteFrameState *effect_sprite;
    Vec3s sound_pos;
    u8 phase;
    u32 kind_index;

    phase = actor->phase;
    switch (phase) {
    case 0:
        if (actor_data->flags & 0x2000) {
            kind_index = (actor_data->action & 0x3FFF) - 1;
            switch (kind_index) {
            case 6:
                use_player = 1;
                /* fall through */
            case 2:
                item_slot = &actor_data->item3;
                break;
            case 5:
                use_player = 1;
                /* fall through */
            case 1:
                item_slot = &actor_data->item2;
                break;
            case 4:
                use_player = 1;
                /* fall through */
            case 0:
                item_slot = &actor_data->item1;
                break;
            case 3:
            default:
                item_slot = 0;
                break;
            }
        } else {
            s32 action_kind = actor_data->action & 0x3FFF;
            switch (action_kind) {
            case 3:
                item_slot = &actor_data->item3;
                break;
            case 2:
                item_slot = &actor_data->item2;
                break;
            case 1:
                item_slot = &actor_data->item1;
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

            actor->flags &= 0xFF7F;

            player_target = use_player;
            if (player_target != 0) {
                SpriteFrameState *target_sprite;

                target = primary_actor_record;
                actor_data->target = target;

                target_sprite = NODE_HEADER(target)->sprite;
                actor_data->targetX = target_sprite->tile_x;
                actor_data->targetY = target_sprite->tile_y;
            } else {
                u32 selected_item_or_sprite;

                /* The item ID is replaced by the target sprite address after selection. */
                selected_item_or_sprite = *item_slot;
                if (item_action_definitions[((u8)selected_item_or_sprite)].kind == 2) {
                    target = actor_data->target;
                    if (target != 0) {
                        selected_item_or_sprite = NODE_HEADER(target)->sprite;
                        actor_data->targetX = ((SpriteFrameState *)selected_item_or_sprite)->tile_x;
                        actor_data->targetY = ((SpriteFrameState *)selected_item_or_sprite)->tile_y;
                    }
                } else {
                    s32 abs_x;
                    s32 abs_y;

                    target = scan_actor_along_heading(
                        actor_data,
                        sprite->tile_x,
                        sprite->tile_y,
                        actor_data->facing,
                        0x10);
                    actor_data->target = target;
                    abs_x = abs(actor_data->targetX);
                    abs_y = abs(actor_data->targetY);
                    actor_data->targetX = abs_x;
                    actor_data->targetY = abs_y;
                }
            }

            sound_pos.x = (u32)motion->x.v >> 16;
            sound_pos.y = (u32)motion->y.v >> 16;
            sound_pos.z = (u32)motion->z.v >> 16;

            if (!(actor->flags & 0x2000)) {
                void *new_effect;

                new_effect = allocate_list_node(0x112, &scene_object_list_anchor.next);
                actor->effect = new_effect;
                effect = new_effect;
                if (effect != 0) {
                    s32 sprite_link;
                    s32 sprite_flags;
                    ObjectPosition *effect_motion;

                    register_node(&effect->header, project_sprite_chain);
                    effect->header.update_callback = effect_update_tag;
                    effect_motion = effect->header.position;
                    *effect_motion = *motion;
                    effect->phase = 0;
                    effect->facing = ((u16)actor_data->facing);
                    sprite_flags = sprite->animation_resource;
                    effect_sprite = effect->header.sprite;

                    effect_sprite->scale_y = 0x1000;
                    effect_sprite->scale_x = 0x1000;
                    effect_sprite->animation_resource = sprite_flags;
                    effect_sprite->flags = sprite->flags;
                    effect_sprite->clut = sprite->clut;
                    sprite_link = sprite->color.word;

                    effect_sprite->frameTable = killer_slot_f_item_use_effect_direction_frames;
                    effect_sprite->color.word = sprite_link;
                }
                actor->flags |= 0x2000;
            }

            /* BUG: The allocation above is not checked. With the node pool exhausted, retail reads through the null effect node
             * here; the low 64 KB is mapped on the console, so the load does not fault. */
            effect_sprite = actor->effect->header.sprite;
            animations = effect_sprite->frameTable;
            direction = VIEW_DIRECTION(actor_data->facing);
            select_sprite_entry(effect_sprite, animations[direction], 0);
            if (create_actor_spell_effect(actor_data, item_slot, use_player,
                              &actor->flags) == 0) {
                return;
            }
            actor->flags &= 0xDFFF;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x703);
            create_two_row_object_group(&sound_pos, (*item_slot - 1) % 3);
            actor->phase++;
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->unk_A4.halves.high--;
        advance_status_timers(actor_data);
        actor_data->actionsLeft--;
        actor->handler = update_dungeon_entity_action_and_facing;
        actor_data->targetY = 0;
        actor_data->targetX = 0;
        actor_data->action &= 0x7FFF;
        return;

    case 1:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        actor->phase++;
        /* fall through */

    case 2:
        if (actor->effect != 0) {
            effect = actor->effect;
            *effect->header.position = *motion;
        }
        if ((sprite->frame_index != 4 ||
             !(sprite->flags & SPRITE_ANIM_STEPPED)) &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        actor->flags |= 0x80;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        if (actor->effect != 0) {
            effect->phase = 0xFF;
            actor->effect = 0;
        }
        sprite->frameTable = killer_slot_f_default_frames;
        select_sprite_entry(
            sprite,
            killer_slot_f_default_frames[VIEW_DIRECTION(actor_data->facing)],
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
        actor->handler = update_dungeon_entity_action_and_facing;
        advance_status_timers(actor_data);
        if (((s8)actor_data->actionsLeft) > 0) {
            actor_data->actionsLeft--;
        }
        actor_data->targetY = 0;
        actor_data->targetX = 0;
        actor_data->action &= 0x7FFF;
        play_sound_if_enabled(0xB4);
        return;

    default:
        return;
    }
}
