#include "script_symbols.h"
#include "town/minigame/snowball.h"
#include "common.h"
#include "town/player/record.h"
#include "shared/game_state.h"
#include "town/event/state.h"
#include "town/scene/collection.h"
#include "town/minigame.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "engine/node.h"
#include "engine/runtime.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "town/player/position.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/player/state.h"


#include "town/menu/indexed_effect_vectors_g00583.h"
#include "shared/pad_state.h"
#include "script_symbols.h"
#include "shared/disc_layout.h"

/* Updates actor movement, animation, scoring, and departure through its state sequence. */
void update_snowball_minigame_actor(TownCollectionActor *actor, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u8 *frames;
    TownCollectionSequence *sequence;
    s32 ground_height;
    GameWork *world;
    TownPlayerRecord *player;
    s32 index;

    frames = NULL;
    sequence = NULL;
    world = &g_game_work;
    player = &town_player_record;

    ground_height = query_ground_height(motion);
    if (actor->state < SNOWBALL_ACTOR_END) {
        s32 sequence_state;

        sequence = actor->sequence;
        sequence_state = sequence->state;
        if (sequence_state == SNOWBALL_END) {
            actor->state = sequence_state;
        }
    }
    add_motion_deltas_to_position(motion);
    if (motion->z.w.i >= ground_height) {
        motion->z.w.i = ground_height;
    }
    advance_sprite_animation_and_textures(sprite);

    switch (actor->state) {
    case SNOWBALL_ACTOR_PLACE:
        motion->x.v = WORLD_UNITS(0x3A0);
        motion->y.v = WORLD_UNITS(0x1E0);
        motion->z.w.i = query_ground_height(motion);
        actor->scene.active = 0;
        actor->timer = 0x40;
        actor->state = SNOWBALL_ACTOR_WALK_DOWN;
                        /* fall through */

    case SNOWBALL_ACTOR_WALK_DOWN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            motion->velocity_y.v = WORLD_UNITS(8);
            frames = snowball_actor_walk_frames;
        }
        if (actor->flags & SNOWBALL_PERFECT_ROUND) {
            s16 timer;

            timer = --actor->timer;
            if (timer >= 0) {
                motion->x.v =
                    (rsin(timer << 7) << 7) + WORLD_UNITS(0x3A0);
            }
        }
        if (motion->y.v > 0x0477FFFF) {
            frames = snowball_actor_turn_frames;
            sprite->flags |= SPRITE_FLIP_X;
            motion->velocity_x.v = WORLD_UNITS(8);
            actor->state = SNOWBALL_ACTOR_TURN;
        }
        break;

    case SNOWBALL_ACTOR_TURN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            frames = snowball_actor_stride_frames;
        }
        if (motion->y.v > 0x048FFFFF) {
            frames = snowball_actor_halt_frames;
            motion->velocity_y.v = 0;
            actor->state = SNOWBALL_ACTOR_WALK_ACROSS;
        }
        break;

    case SNOWBALL_ACTOR_WALK_ACROSS:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            frames = snowball_actor_stride_frames;
        }
        if (motion->x.v > 0x03DFFFFF) {
            frames = snowball_actor_jump_animation;
            motion->velocity_z.v = WORLD_UNITS(-16);
            actor->state = SNOWBALL_ACTOR_JUMP;
        }
        break;

    case SNOWBALL_ACTOR_JUMP:
    {
        s32 x;

        x = motion->x.v;
        motion->velocity_z.v += WORLD_UNITS(9) / 2;
        if (x >= WORLD_UNITS(0x420)) {
            motion->velocity_x.v = motion->velocity_z.v = 0;
            actor->scene.active = 1;
            actor->state = SNOWBALL_ACTOR_WAIT;
        }
    }
        break;

    case SNOWBALL_ACTOR_WAIT:
        if (player->action_callback == update_actor_with_interaction_state) {
            actor->timer = 7;
            player->action_callback = update_actor_movement_and_interaction;
            actor->scene.active = 0;
            actor->state = SNOWBALL_ACTOR_LIFTED;
        }
        break;

    case SNOWBALL_ACTOR_LIFTED:
    {
        ObjectPosition *target;
        s32 target_height;
        s32 base_height;

        target = &view_reference_entity;
        motion->velocity_x.v =
            (target->x.v - motion->x.v) >> 1;
        motion->velocity_y.v =
            (target->y.v - motion->y.v) >> 1;
        target_height = target->z.v + town_target_height_offset;
        base_height = motion->z.v + WORLD_UNITS(8);
        motion->velocity_z.v = (target_height - base_height) >> 1;
        add_motion_deltas_to_position(motion);
        player->action_callback = update_actor_movement_and_interaction;
        actor->timer--;
        if (actor->timer <= 0) {
            player->action_callback = update_actor_movement_and_interaction;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            actor->state = SNOWBALL_ACTOR_CARRY_STAND;
        }
    }
        break;

    case SNOWBALL_ACTOR_CARRY_STAND:
    case SNOWBALL_ACTOR_CARRY_AIM:
    case SNOWBALL_ACTOR_CARRY_CURVE:
    {
        ObjectPosition *target;

        target = &view_reference_entity;
        motion->x.v = target->x.v;
        {
            s32 *y = &motion->y.v;

            *y = target->y.v;
        }
        motion->z.v =
            target->z.v + town_target_height_offset - WORLD_UNITS(8);
        if (world->controller.pressed & PAD_CROSS) {
            if (target->z.w.i == 0) {
                if (actor->state == SNOWBALL_ACTOR_CARRY_CURVE) {
                    sequence->speed = 0x100000;
                    frames = snowball_actor_throw_frames;
                } else {
                    player->action_callback = update_actor_position_and_interaction;
                    motion->velocity_z.v = WORLD_UNITS(16);
                }
                sequence->flags &= ~TOWN_COLLECTION_IN_GUTTER;
                actor->state++;
            } else {
                player->action_callback = update_actor_movement_and_interaction;
            }
            if (actor->state == SNOWBALL_ACTOR_ROLL) {
                SD_Call(AUDIO_SNOWBALL_ROLL);
            }
        }
    }
        break;

    case SNOWBALL_ACTOR_ROLL:
    {
        s32 velocity_y;
        s32 x;

        motion->velocity_x.v =
            (sequence->speed >> 12) *
            rsin(sequence->angle);
        velocity_y = ((-sequence->speed) >> 12) *
            rcos(sequence->angle);
        motion->velocity_y.v = velocity_y;
        if (velocity_y > WORLD_UNITS(-4)) {
            motion->velocity_y.v = WORLD_UNITS(-4);
        }
        sequence->angle -= sequence->angle_step >> 4;

        if (motion->z.v > 0) {
            u16 flags;

            flags = sequence->flags;
            if (!(flags & TOWN_COLLECTION_IN_GUTTER)) {
                sequence->flags = flags | TOWN_COLLECTION_IN_GUTTER;
                SD_Call(AUDIO_SNOWBALL_GUTTER);
            }
            x = motion->x.v;
            motion->z.v = WORLD_UNITS(32);
            if (x < WORLD_UNITS(0x420)) {
                if (x < WORLD_UNITS(0x3C0)) {
                    if (x <= WORLD_UNITS(0x380)) {
                        motion->x.v = WORLD_UNITS(0x388);
                    }
                } else {
                    motion->x.v = WORLD_UNITS(0x3B8);
                }
            } else {
                if (x >= WORLD_UNITS(0x4C0)) {
                    motion->x.v = WORLD_UNITS(0x4B8);
                } else if (x <= WORLD_UNITS(0x480)) {
                    motion->x.v = WORLD_UNITS(0x488);
                }
            }
            sequence->angle = -sequence->angle >> 1;
        }

        if (motion->y.v <= WORLD_UNITS(0x1E0)) {
            s32 round_score;

            SD_Call(AUDIO_SNOWBALL_STOP_ROLL);
            SD_Call(AUDIO_SNOWBALL_STOP_GUTTER);
            round_score = snowball_round_scores[sequence->round_index];
            if (round_score == SNOWBALL_TARGET_COUNT) {
                s32 scale;
                void (*update_callback)();

                SD_Call(AUDIO_PICKUP_OR_PERFECT_ROUND);
                index = 1;
                scale = ONE;
                update_callback = follow_source_position_until_timer_expires;
                actor->flags |= SNOWBALL_PERFECT_ROUND;
                while (index >= 0) {
                    ObjectNodeHeader *particle;

                    particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
                    if (particle != NULL) {
                        SpriteFrameState *follower_sprite;
                        SceneEffectCopyObject *link;

                        follower_sprite = particle->sprite;
                        register_node(particle, project_sprite_chain);
                        link = NODE_BODY(particle);
                        follower_sprite->color.word = COLOR_NEUTRAL;
                        follower_sprite->scale_x = follower_sprite->scale_y = scale;
                        link->source = motion;
                        link->timer = 0x78;
                        particle->update_callback = update_callback;
                        select_record_entry_and_value(follower_sprite, snowball_actor_sprites, index * 4);
                    }
                    index--;
                }
            } else {
                actor->flags &= SNOWBALL_CLEAR_PERFECT_ROUND;
            }
            frames = snowball_actor_finish_frames;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            actor->timer = 0x14;
            actor->state = SNOWBALL_ACTOR_RETURN;
        }
    }
        break;

    case SNOWBALL_ACTOR_RETURN:
    {
        s32 home_x_dist;
        u16 flags;
        s32 y;

        flags = sprite->flags;
        if ((flags & SPRITE_ANIM_DONE) && actor->timer > 0) {
            frames = snowball_actor_walk_frames;
            sprite->flags = flags | SPRITE_ANIM_PAUSED;
        }
        if (motion->x.v > WORLD_UNITS(0x3A0)) {
            sprite->flags &= ~SPRITE_FLIP_X;
        } else {
            sprite->flags |= SPRITE_FLIP_X;
        }
        y = motion->y.v;
        motion->y.v = y + ((WORLD_UNITS(0x1E0) - y) >> 1);
        actor->timer--;
        if (actor->timer == 0) {
            s32 actor_x;

            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            actor_x = motion->x.v;
            if (actor_x > WORLD_UNITS(0x3A8)) {
                motion->velocity_x.v = WORLD_UNITS(-8);
            } else if (actor_x < WORLD_UNITS(0x398)) {
                motion->velocity_x.v = WORLD_UNITS(8);
            } else {
                frames = snowball_actor_halt_frames;
                motion->velocity_x.v = 0;
                motion->x.v = WORLD_UNITS(0x3A0);
            }
        }
        if (motion->x.v >= WORLD_UNITS(0x3BC) && motion->x.v <= WORLD_UNITS(0x484)) {
            motion->z.v = 0;
        } else {
            motion->z.v = WORLD_UNITS(32);
        }

        home_x_dist = motion->x.v;
        home_x_dist -= WORLD_UNITS(0x3A0);
        home_x_dist = abs(home_x_dist);
        if (home_x_dist <= WORLD_UNITS(8) && actor->timer < 0) {
            sequence->flags |= TOWN_COLLECTION_THROW_DONE;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            actor->state = SNOWBALL_ACTOR_PLACE;
        }
    }
        break;

    case SNOWBALL_ACTOR_END:
    {
        s16 best_score;
        s32 attenuation_mode;
        s32 score_total;

        score_total = 0;
        for (index = SNOWBALL_LAST_ROUND; index >= 0; index--) {
            score_total += snowball_round_scores[index];
        }

        best_score = GAME_STATE->snowball_best_score;
        attenuation_mode = CD_CUE_FULL_LEVEL;

        if (best_score < score_total || score_total == SNOWBALL_PERFECT_SCORE) {
            sound_set_cd_cue_parameters(attenuation_mode, DISC_TOWN_SOUND, TOWN_SOUND_RECORD_FROM,
                                        TOWN_SOUND_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            GAME_STATE->snowball_best_score = score_total;
            set_resident_bit(F_sbs12_pad12); /* a new best score, or all */
        } else {
            sound_set_cd_cue_parameters(attenuation_mode, DISC_TOWN_SOUND, TOWN_SOUND_NO_RECORD_FROM,
                                        TOWN_SOUND_NO_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            clear_resident_bit(F_sbs12_pad12);
        }
        frames = snowball_actor_walk_frames;
        motion->velocity_y.v = WORLD_UNITS(8);
        actor->timer = 0x1E;
        actor->state++;
    }
                        /* fall through */

    case SNOWBALL_ACTOR_HOP_1:
    case SNOWBALL_ACTOR_HOP_2:
        actor->timer--;
        if (actor->timer <= 0) {
            motion->velocity_y.v = 0;
            motion->velocity_z.v = WORLD_UNITS(-16);
            actor->state++;
        }
        break;

    case SNOWBALL_ACTOR_IN_AIR_1:
    case SNOWBALL_ACTOR_IN_AIR_2:
    {
        s32 height;

        height = motion->z.v;
        motion->velocity_z.v += WORLD_UNITS(2);
        if (height >= WORLD_UNITS(32)) {
            motion->z.v = WORLD_UNITS(32);
            motion->velocity_z.v = 0;
            actor->state++;
        }
    }
        break;

    case SNOWBALL_ACTOR_TURN_1:
        frames = snowball_actor_turn_frames;
        actor->state++;
        break;

    case SNOWBALL_ACTOR_TURN_2:
        frames = snowball_actor_halt_frames;
        actor->state++;
        break;

    case SNOWBALL_ACTOR_TURN_3:
        frames = snowball_actor_stride_frames;
        actor->state++;
        break;

    case SNOWBALL_ACTOR_FADE_BEGIN:
        motion->velocity_y.v = WORLD_UNITS(-8);
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->color.word = COLOR_BRIGHT_GRAY;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        frames = snowball_actor_fadeout_frames;
        actor->state++;
        break;

    case SNOWBALL_ACTOR_FADE:
        sprite->color.word += -0x80808;
        if ((u8)(sprite->color).word < 0x11) {
            actor->state++;
        }
        break;

    case SNOWBALL_ACTOR_REMOVE:
        unlink_scene_list_node(actor);
        NODE_MARK_REMOVE(actor);
        return;

    default:
        break;
    }

    if (frames != NULL) {
        select_record_entry_and_value(sprite, frames, 0);
    }

}
