#include "shared/actor_property_flags.h"

struct ObjectPosition;
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect.h"
#include "dungeon/effect/object.h"
#include "dungeon/level.h"
#include "dungeon/effect/state.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/effect/screen.h"
extern u8 player_attack_frame_groups[];
extern u8 player_attack_followup_frames[];
extern u8 player_attack_frame_groups_alt[];

/* Advances the attack and mixing sequence, resetting element flags at its start and finish. */
void advance_actor_attack_sequence(PlayerRecord *player, ObjectPosition *motion, void *animation, ActorRecord *actor) {
    u8 *windup_animations;
    u8 *attack_animations;
    u8 *mix_animations;
    s32 sound_id;
    s32 vertical_velocity;
    s32 unused_result;
    s32 launch_direction_offset;
    s32 resume_direction_offset;
    u16 attack_delay;
    u16 mix_delay;
    u16 return_delay;
    u8 jt_index;

#define motion motion
#define animation animation
    jt_index = player->actor.action_phase;
    switch (jt_index) {
    case 0:
        actor->flags14 = (s32) (actor->flags14 & ~ACTOR_ELEMENT_MASK);
        player->actor.action_phase = (u8) (player->actor.action_phase + 1);
        attack_spell_used_flag[0] = 0;
        return;
    case 1:
        if (player->actor.unk_A4.halves.high.u != 0) {
            (*(u8 **)((u8 *)animation + 0x2C)) = actor_attack_frames;
            set_sprite_animation_frame(animation, actor_attack_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0,
                1);
            player->action_frames = 0;
            if ((u16) player->actor.unk_A4.halves.high.u >= 2U) {
                return;
            }
        } else {
            player->trail_sprite_source = 0;
        }
        player->actor.action_state_flags = (u16) (player->actor.action_state_flags & 0xDFFF);
        player->actor.action_phase = (u8) (player->actor.action_phase + 1);
    case 2:
        if (player->actor.unk_A4.halves.high.u == 0) {
            select_nearby_target_and_initialize_slot(NODE_HEADER(actor), motion, 8, 0x300);
            (*(u8 **)((u8 *)animation + 0x2C)) = player_attack_target_select_direction_frames;
            set_sprite_animation_frame(animation, player_attack_target_select_direction_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0,
                1);
            player->action_frames = 0;
            player->actor.action_phase = (u8) (player->actor.action_phase + 1);
            return;
        }
        break;
    case 3:
        if (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0xE000) {
            launch_direction_offset = (actor->facing >> 8) & 0xE;
            motion->velocity_x.v = (dir_step_x[launch_direction_offset >> 1] << 0x11);
            motion->velocity_y.v = (dir_step_y[launch_direction_offset >> 1] << 0x11);
            motion->velocity_z.v = 0xFFEBC000;
            (*(u8 **)((u8 *)animation + 0x2C)) = player_attack_leap_direction_frames;
            set_sprite_animation_frame(animation, player_attack_leap_direction_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0,
                1);
            {
                u8 *next_animations;

                if ((actor->weapon) != 0) {
                    next_animations = player_attack_frame_groups;
                } else {
                    next_animations = player_attack_frame_groups_alt;
                }
                player->action_frames = next_animations;
            }
            player->actor.action_state_flags = (u16) (player->actor.action_state_flags & 0xFFF7);
            player->actor.action_phase = (u8) (player->actor.action_phase + 1);
            return;
        }
        break;
    case 4:
        if (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0xE000) {
            windup_animations = player->action_frames;
            (*(u8 **)((u8 *)animation + 0x2C)) = windup_animations;
            set_sprite_animation_frame(animation, *(windup_animations + (((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
                >> 9) & 7)), 0, 1);
            {
                u8 *next_v1;

                if ((actor->weapon) != 0) {
                    next_v1 = player_attack_strike_direction_frames;
                } else {
                    next_v1 = player_attack_strike_alt_direction_frames;
                }
                    player->action_frames = next_v1;
            }
            player->actor.action_phase = (u8) (player->actor.action_phase + 1);
            return;
        }
        break;
    case 5:
        if (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0xE000) {
            if ((u8)(player->actor.unk_A8) != 0) {
                attack_spell_used_flag[0] = 1;
                player->actor.action_phase = (u8) (player->actor.action_phase + 1);
                return;
            }
            player->actor.action_timer = 4U;
            player->actor.action_phase = (u8) (player->actor.action_phase + 0xA);
            return;
        }
        break;
    case 15:
        attack_delay = player->actor.action_timer - 1;
        player->actor.action_timer = attack_delay;
        if (((attack_delay << 0x10) <= 0) || (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0x8000)) {
            sound_id = 0x606;
            if ((actor->weapon) != 0) {
                sound_id = 0x605;
            }
            play_sound_if_enabled(sound_id);
            attack_animations = player->action_frames;
            (*(u8 **)((u8 *)animation + 0x2C)) = attack_animations;
            set_sprite_animation_frame(animation, *(attack_animations + (((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
                >> 9) & 7)), 0, 1);
            player->action_frames = player_attack_start_frames;
            player->actor.action_timer = 2U;
            player->actor.action_phase = 7U;
            return;
        }
        break;
    case 6:
        ((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v = (u16) (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v
            | 0x800);
        player->actor.action_state_flags = (u16) (player->actor.action_state_flags | 8);
        vertical_velocity = motion->velocity_z.v;
        motion->velocity_x.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_z.v = 0;
        mix_delay = player->actor.action_timer - 1;
        player->actor.action_timer = mix_delay;
        attack_saved_velocity_z[0] = vertical_velocity;
        if ((s16)mix_delay < 0) {
            resume_direction_offset = (actor->facing >> 8) & 0xE;
            motion->velocity_x.v = (dir_step_x[resume_direction_offset >> 1] << 0x11);
            motion->velocity_y.v = (dir_step_y[resume_direction_offset >> 1] << 0x11);
            motion->velocity_z.v = vertical_velocity;
            ((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v =
                (u16) (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0xF7FF);
            player->actor.action_timer = 4U;
            player->actor.action_state_flags = (u16) (player->actor.action_state_flags & 0xFFF7);
            player->actor.action_phase = (u8) (player->actor.action_phase + 1);
            create_oriented_offset_effect(NODE_HEADER(player), player->trail_sprite_source, 0x40);
            mix_animations = player->action_frames;
            (*(u8 **)((u8 *)animation + 0x2C)) = mix_animations;
            set_sprite_animation_frame(animation, *(mix_animations + (((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
                >> 9) & 7)), 0, 1);
            player->action_frames = player_attack_start_frames;
            apply_spell_element_bonus((u8)(player->actor.unk_A8), actor->target, actor);
            return;
        }
        break;
    case 7:
        if (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0x8000) {
            player->actor.action_timer = 0U;
        } else {
            player->actor.action_timer = player->actor.action_timer - 1;
        }
        if (player->actor.action_timer == 0) {
            if (player->special_attack == 0) {
                ActorRecord *attack_target;

                attack_target = (ActorRecord *)resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
                if (attack_target != 0) {
                    update_attached_effect_state((u8)(player->actor.unk_A8), (s32)(unsigned long)attack_target, actor);
                    (*(u8 *)&player->actor.unk_A8) = 0U;
                } else {
                    attack_target = actor->target;
                    if (attack_target != 0) {
                        actor->target = 0;
                        attack_target->flags1C = (s32) (attack_target->flags1C & 0xEFFFFFFF);
                        NODE_HEADER(attack_target)->sprite->color.word = 0x808080;
                        }
                }
            } else {
                ActorRecord *attached_object;

                attached_object = actor->target;
                if (attached_object != 0) {
                    attached_object->flags14 = (s32) (attached_object->flags14 | 0x01000000);
                }
            }
        }
        if ((player->actor.action_timer <= 0)
            && (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0xE000)) {
            (*(u8 **)((u8 *)animation + 0x2C)) = player_attack_start_frames;
            set_sprite_animation_frame(animation, player_attack_start_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0,
                1);
            player->action_frames = player_attack_followup_frames;
            player->actor.action_phase = (u8) (player->actor.action_phase + 1);
        }
                /* fallthrough */
    case 8:
        if (player->actor.unk_A0.parts.high & 0x10) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if ((u8)(player->actor.unk_A8) != 0) {
                (*(u8 *)&player->actor.unk_A8) = 0U;
            }
            if (player->actor.action_timer <= 0) {
                (*(u8 **)((u8 *)animation + 0x2C)) = player_attack_followup_frames;
                set_sprite_animation_frame(animation, player_attack_followup_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
                    >> 9) & 7], 0, 1);
                player->action_frames = player_attack_frames;
                player->actor.action_phase = 9U;
                return;
            }
        }
        break;
    case 9:
    {
        s32 delta_x;
        s32 delta_y;

        if (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0xE000) {
            motion->velocity_z.v = 0;
            (*(u8 **)((u8 *)animation + 0x2C)) = player_attack_frames;
            set_sprite_animation_frame(animation, player_attack_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0,
                1);
            player->actor.action_timer = 2U;
            delta_x = ((Rec_D_80082E80 *)animation)->unk_24 << 6;
            delta_y = motion->x.w.i;
            delta_y -= 0x20;
            delta_x -= delta_y;
            motion->velocity_x.v = ((delta_x << 0x10) / player->actor.action_timer);
            delta_y = motion->y.w.i - 0x20;
            motion->velocity_y.v = ((s32) (((((Rec_D_80082E80 *)animation)->unk_25 << 6) - delta_y)
                << 0x10) / player->actor.action_timer);
load_state_9b:
bump_state_9b:
            player->actor.action_phase = (u8) (player->actor.action_phase + 1);
            return;
        }
        break;
    }
    case 10:
    {
        DungeonGlobalStatus *end_base;
        s32 end_mask;
        s32 end_timer_state;
        return_delay = player->actor.action_timer - 1;
        player->actor.action_timer = return_delay;
        if (((return_delay << 0x10) <= 0) || (((Rec_D_80082E80 *)animation)->unk_14.at00_u16.v & 0x8000)) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, ((Rec_D_80082E80 *)animation)->unk_24, ((Rec_D_80082E80 *)animation)->unk_25);
            {
                SpriteFrameState *case10_animation;
                case10_animation = animation;
                case10_animation->frameTable = player_attack_end_direction_frames;
                set_sprite_animation_frame(case10_animation, player_attack_end_direction_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
                    >> 9) & 7], 0, 1);
            }
            process_unflagged_linked_entries(actor->next_actor_header);
            end_base = (s32 *)(&g_dungeon_status.turn_scale);
            end_mask = ~ACTOR_ELEMENT_MASK;
            end_base->flags = (u16) (end_base->flags | 0x412);
            player->actor.unk_8C.handler = handle_player_input;
            end_timer_state = attack_spell_used_flag[0];
            actor->flags14 &= end_mask;
            if (end_timer_state == 0) {
                end_base->active_actor = 0;
            }
            player->actor.action_timer = 0U;
        }
        break;
    }
    default:
        break;
    }
}
#undef motion
#undef animation
