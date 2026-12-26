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
void update_snowball_minigame_actor(TownCollectionActor *object, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u8 *effect;
    TownCollectionSequence *actor;
    s32 ground_height;
    s16 state;
    u16 state_bits;
    GameWork *world;
    TownPlayerRecord *player;
    s32 index;

    effect = NULL;
    actor = NULL;
    world = &g_game_work;
    player = &scene_object_payload_alias;

    ground_height = query_lowered_transform_position(motion);
    if (object->state < SNOWBALL_ACTOR_END) {
        s32 actor_state;

        actor = object->sequence;
        actor_state = actor->state;
        if (actor_state == SNOWBALL_END) {
            object->state = actor_state;
        }
    }
    add_motion_deltas_to_position(motion);
    if (motion->z.w.i >= ground_height) {
        motion->z.w.i = ground_height;
    }
    advance_sprite_animation_and_textures(sprite);

    state = object->state;
    state_bits = object->state;
    switch (state) {
    case SNOWBALL_ACTOR_PLACE:
        motion->x.v = WORLD_UNITS(0x3A0);
        motion->y.v = WORLD_UNITS(0x1E0);
        motion->z.w.i = query_lowered_transform_position(motion);
        object->scene.active = 0;
        object->timer = 0x40;
        object->state = SNOWBALL_ACTOR_WALK_DOWN;
                        /* fall through */

    case SNOWBALL_ACTOR_WALK_DOWN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            motion->velocity_y.v = WORLD_UNITS(8);
            effect = snowball_actor_walk_frames;
        }
        if (object->flags & 1) {
            s16 timer;

            timer = --object->timer;
            if (timer >= 0) {
                motion->x.v =
                    (rsin(timer << 7) << 7) + 0x03A00000;
            }
        }
        if (motion->y.v > 0x0477FFFF) {
            effect = snowball_actor_turn_frames;
            sprite->flags |= SPRITE_FLIP_X;
            motion->velocity_x.v = WORLD_UNITS(8);
            object->state = SNOWBALL_ACTOR_TURN;
        }
        break;

    case SNOWBALL_ACTOR_TURN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            effect = snowball_actor_stride_frames;
        }
        if (motion->y.v > 0x048FFFFF) {
            effect = snowball_actor_halt_frames;
            motion->velocity_y.v = 0;
            object->state = SNOWBALL_ACTOR_WALK_ACROSS;
        }
        break;

    case SNOWBALL_ACTOR_WALK_ACROSS:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            effect = snowball_actor_stride_frames;
        }
        if (motion->x.v > 0x03DFFFFF) {
            effect = snowball_actor_jump_animation;
            motion->velocity_z.v = WORLD_UNITS(-16);
            object->state = SNOWBALL_ACTOR_JUMP;
        }
        break;

    case SNOWBALL_ACTOR_JUMP:
    {
        s32 x;

        x = motion->x.v;
        motion->velocity_z.v += WORLD_UNITS(9) / 2;
        if (x > 0x041FFFFF) {
            motion->velocity_x.v = motion->velocity_z.v = 0;
            object->scene.active = 1;
            object->state = SNOWBALL_ACTOR_WAIT;
        }
    }
        break;

    case SNOWBALL_ACTOR_WAIT:
        if (player->action_callback == update_actor_with_interaction_state) {
            object->timer = 7;
            player->action_callback = update_actor_movement_and_interaction;
            object->scene.active = 0;
            object->state = SNOWBALL_ACTOR_LIFTED;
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
        base_height = motion->z.v + 0x80000;
        motion->velocity_z.v = (target_height - base_height) >> 1;
        add_motion_deltas_to_position(motion);
        player->action_callback = update_actor_movement_and_interaction;
        object->timer--;
        if (object->timer <= 0) {
            player->action_callback = update_actor_movement_and_interaction;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            object->state = SNOWBALL_ACTOR_CARRY_STAND;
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
            target->z.v + town_target_height_offset - 0x80000;
        if (world->pressed_buttons & PAD_CROSS) {
            if (target->z.w.i == 0) {
                if (object->state == SNOWBALL_ACTOR_CARRY_CURVE) {
                    actor->speed = 0x100000;
                    effect = snowball_actor_throw_frames;
                } else {
                    player->action_callback = update_actor_position_and_interaction;
                    motion->velocity_z.v = WORLD_UNITS(16);
                }
                actor->flags &= ~TOWN_COLLECTION_IN_GUTTER;
                object->state++;
            } else {
                player->action_callback = update_actor_movement_and_interaction;
            }
            if (object->state == SNOWBALL_ACTOR_ROLL) {
                SD_Call(0x700);
            }
        }
    }
        break;

    case SNOWBALL_ACTOR_ROLL:
    {
        s32 velocity_y;
        s32 x;

        motion->velocity_x.v =
            (actor->speed >> 12) *
            rsin(actor->angle);
        velocity_y = ((-actor->speed) >> 12) *
            rcos(actor->angle);
        motion->velocity_y.v = velocity_y;
        if (velocity_y > -0x40000) {
            motion->velocity_y.v = WORLD_UNITS(-4);
        }
        actor->angle =
            actor->angle - (actor->angle_step >> 4);

        if (motion->z.v > 0) {
            u16 flags;

            flags = actor->flags;
            if (!(flags & TOWN_COLLECTION_IN_GUTTER)) {
                actor->flags = flags | TOWN_COLLECTION_IN_GUTTER;
                SD_Call(0x701);
            }
            x = motion->x.v;
            motion->z.v = WORLD_UNITS(32);
            if (x <= 0x041FFFFF) {
                if (x <= 0x03BFFFFF) {
                    if (x <= 0x03800000) {
                        motion->x.v = WORLD_UNITS(0x388);
                    }
                } else {
                    motion->x.v = WORLD_UNITS(0x3B8);
                }
            } else {
                if (x > 0x04BFFFFF) {
                    motion->x.v = WORLD_UNITS(0x4B8);
                } else if (x <= 0x04800000) {
                    motion->x.v = WORLD_UNITS(0x488);
                }
            }
            actor->angle = -actor->angle >> 1;
        }

        if (motion->y.v <= WORLD_UNITS(0x1E0)) {
            s32 terrain;

            SD_Call(0x1700);
            SD_Call(0x1701);
            terrain = snowball_round_scores[actor->round_index];
            if (terrain == 8) {
                s32 scale;
                void (*particle_data)();

                SD_Call(0x505);
                index = 1;
                scale = ONE;
                particle_data = copy_scene_effect_until_timer_expires;
                object->flags |= 1;
                while (index >= 0) {
                    ObjectNodeHeader *particle;

                    particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
                    if (particle != NULL) {
                        SpriteFrameState *part;
                        SceneEffectCopyObject *link;

                        part = particle->sprite;
                        register_node(particle, project_sprite_chain);
                        link = NODE_BODY(particle);
                        part->color.word = COLOR_NEUTRAL;
                        part->scale_x = part->scale_y = scale;
                        link->source = motion;
                        link->timer = 0x78;
                        particle->update_callback = particle_data;
                        select_record_entry_and_value(part, snowball_actor_sprites, index * 4);
                    }
                    index--;
                }
            } else {
                object->flags &= -2;
            }
            effect = snowball_actor_finish_frames;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            object->timer = 0x14;
            object->state = SNOWBALL_ACTOR_RETURN;
        }
    }
        break;

    case SNOWBALL_ACTOR_RETURN:
    {
        s32 center_dist;
        u16 flags;
        s32 y;

        flags = sprite->flags;
        if ((flags & SPRITE_ANIM_DONE) && object->timer > 0) {
            effect = snowball_actor_walk_frames;
            sprite->flags = flags | SPRITE_ANIM_PAUSED;
        }
        if (motion->x.v > WORLD_UNITS(0x3A0)) {
            sprite->flags &= ~SPRITE_FLIP_X;
        } else {
            sprite->flags |= SPRITE_FLIP_X;
        }
        y = motion->y.v;
        motion->y.v = y + ((0x01E00000 - y) >> 1);
        object->timer--;
        if (object->timer == 0) {
            s32 actor_x;

            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            actor_x = motion->x.v;
            if (actor_x > 0x03A80000) {
                motion->velocity_x.v = WORLD_UNITS(-8);
            } else if (actor_x <= 0x0397FFFF) {
                motion->velocity_x.v = WORLD_UNITS(8);
            } else {
                effect = snowball_actor_halt_frames;
                motion->velocity_x.v = 0;
                motion->x.v = WORLD_UNITS(0x3A0);
            }
        }
        if (motion->x.v >= WORLD_UNITS(0x3BC) && motion->x.v <= WORLD_UNITS(0x484)) {
            motion->z.v = 0;
        } else {
            motion->z.v = WORLD_UNITS(32);
        }

        center_dist = motion->x.v;
        center_dist -= 0x03A00000;
        center_dist = abs(center_dist);
        if (center_dist <= 0x80000 && object->timer < 0) {
            actor->flags |= TOWN_COLLECTION_THROW_DONE;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            object->state = SNOWBALL_ACTOR_PLACE;
        }
    }
        break;

    case SNOWBALL_ACTOR_END:
    {
        s16 best_score;
        s32 zero;
        s32 score_total;

        score_total = 0;
        index = 7;
        do {
            score_total += snowball_round_scores[index];
            index--;
        } while (index >= 0);

        best_score = GAME_STATE->snowball_best_score;
        zero = 0;

        if (best_score < score_total || score_total == 0x40) {
            sound_set_cd_cue_parameters(zero, DISC_TOWN_SOUND, TOWN_SOUND_RECORD_FROM, TOWN_SOUND_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            GAME_STATE->snowball_best_score = score_total;
            set_resident_bit(F_sbs12_pad12); /* a new best score, or all */
        } else {
            sound_set_cd_cue_parameters(zero, DISC_TOWN_SOUND, zero, TOWN_SOUND_NO_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            clear_resident_bit(F_sbs12_pad12);
        }
        effect = snowball_actor_walk_frames;
        motion->velocity_y.v = WORLD_UNITS(8);
        object->timer = 0x1E;
        object->state++;
    }
                        /* fall through */

    case SNOWBALL_ACTOR_HOP_1:
    case SNOWBALL_ACTOR_HOP_2:
        object->timer--;
        if (object->timer <= 0) {
            motion->velocity_y.v = 0;
            motion->velocity_z.v = WORLD_UNITS(-16);
            object->state++;
        }
        break;

    case SNOWBALL_ACTOR_IN_AIR_1:
    case SNOWBALL_ACTOR_IN_AIR_2:
    {
        s32 height;

        height = motion->z.v;
        motion->velocity_z.v += WORLD_UNITS(2);
        if (height > 0x1FFFFF) {
            motion->z.v = WORLD_UNITS(32);
            motion->velocity_z.v = 0;
            object->state++;
        }
    }
        break;

    case SNOWBALL_ACTOR_TURN_1:
        effect = snowball_actor_turn_frames;
        object->state = state_bits + 1;
        break;

    case SNOWBALL_ACTOR_TURN_2:
        effect = snowball_actor_halt_frames;
        object->state = state_bits + 1;
        break;

    case SNOWBALL_ACTOR_TURN_3:
        effect = snowball_actor_stride_frames;
        object->state = state_bits + 1;
        break;

    case SNOWBALL_ACTOR_FADE_BEGIN:
        motion->velocity_y.v = WORLD_UNITS(-8);
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->color.word = 0x00C0C0C0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect = snowball_actor_fadeout_frames;
        object->state++;
        break;

    case SNOWBALL_ACTOR_FADE:
        sprite->color.word += -0x80808;
        if ((u8)(sprite->color).word < 0x11) {
            object->state++;
        }
        break;

    case SNOWBALL_ACTOR_REMOVE:
        unlink_scene_list_node(object);
        NODE_MARK_REMOVE(object);
        return;

    default:
        break;
    }

    if (effect != NULL) {
        select_record_entry_and_value(sprite, effect, 0);
    }

}
