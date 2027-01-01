#include "script_symbols.h"
#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/collection.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "town/scene/object.h"
#include "town/scene/collision.h"
#include "town/scene/animation/score_motion_data.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/object/menu_visual_data.h"
#include "shared/object_node_flags.h"
#include "script_symbols.h"
#include "shared/object_flags.h"
#include "shared/pad_buttons.h"
#include "shared/audio_commands.h"

/* The actor of the older snowball game: it is picked up, thrown and returns each round; at the end it checks the
 * total for a record and leaves. */
void old_snowball_update_actor(TownCollectionActor *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 count_sum_or_color;
    s32 jump_x;
    s32 x_before_clamp;
    s32 velocity_component;
    s32 current_y;
    s32 current_x;
    s32 home_dx;
    s32 loop_index;
    void *animation_descriptor;
    s32 next_phase;
    s32 launch_speed;
    s32 sway_ticks;
    u16 sequence_flags;
    u16 sprite_flags;
    s32 floor_height;
    ObjectNodeHeader *spawned_object;
    SceneEffectCopyObject *follower;
    TownCollectionSequence *sequence;
    SpriteFrameState *follower_sprite;
    DevkitGameWork *work;
    TownPlayerRecord *player;

    animation_descriptor = NULL;
    sequence = NULL;
    work = &devkit_game_work;
    player = &devkit_player_record;
    floor_height = old_minigame_query_ground_height(position);
    if (actor->state < SNOWBALL_ACTOR_END) {
        sequence = actor->sequence;
        if (sequence->state == SNOWBALL_END) {
            actor->state = SNOWBALL_ACTOR_END;
        }
    }
    old_minigame_add_motion_deltas_to_position(position);
    if (position->z.w.i >= floor_height) {
        position->z.w.i = floor_height;
    }
    old_minigame_advance_sprite_animation_and_textures(sprite);
    switch (actor->state) {
    case SNOWBALL_ACTOR_PLACE:
        position->x.v = WORLD_UNITS(928);
        position->y.v = WORLD_UNITS(480);
        position->z.w.i = old_minigame_query_ground_height(position);
        actor->timer = 64;
        actor->scene.active = 0;
        actor->state = SNOWBALL_ACTOR_WALK_DOWN;
    /* fallthrough */
    case SNOWBALL_ACTOR_WALK_DOWN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            position->velocity_y.v = WORLD_UNITS(8);
            animation_descriptor = collection_actor_walk_frames;
        }
        if (actor->flags & SNOWBALL_PERFECT_ROUND) {
            sway_ticks = --actor->timer;
            if (sway_ticks >= 0) {
                position->x.v = (old_minigame_rsin(sway_ticks << 7) << 7) + WORLD_UNITS(928);
            }
        }
        if (position->y.v > 0x0477FFFF) {
            sprite->flags |= SPRITE_FLIP_X;
            position->velocity_x.v = WORLD_UNITS(8);
            animation_descriptor = collection_actor_turn_frames;
            actor->state = SNOWBALL_ACTOR_TURN;
        }
        if (animation_descriptor != NULL) {
            old_minigame_select_sprite_source_entry(sprite, animation_descriptor, 0);
        }
        return;
    case SNOWBALL_ACTOR_TURN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            animation_descriptor = collection_actor_advance_frames;
        }
        if (position->y.v > 0x048FFFFF) {
            next_phase = SNOWBALL_ACTOR_WALK_ACROSS;
            animation_descriptor = collection_actor_stop_frames;
            position->velocity_y.v = 0;
            actor->state = next_phase;
        }
        break;
    case SNOWBALL_ACTOR_WALK_ACROSS:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            animation_descriptor = collection_actor_advance_frames;
        }
        if (position->x.v > 0x03DFFFFF) {
            position->velocity_z.v = WORLD_UNITS(-16);
            animation_descriptor = collection_actor_jump_frames;
            actor->state = SNOWBALL_ACTOR_JUMP;
        }
        break;
    case SNOWBALL_ACTOR_JUMP:
        jump_x = position->x.v;
        position->velocity_z.v += WORLD_UNITS(9) / 2;
        if (jump_x >= WORLD_UNITS(1056)) {
            position->velocity_x.v = position->velocity_z.v = 0;
            actor->scene.active = 1;
            actor->state = SNOWBALL_ACTOR_WAIT;
        }
        break;
    case SNOWBALL_ACTOR_WAIT:
        if (player->action_callback == old_minigame_update_actor_with_interaction_state) {
            actor->timer = 7;
            player->action_callback = old_minigame_update_actor_movement_and_interaction;
            actor->scene.active = 0;
            actor->state = SNOWBALL_ACTOR_LIFTED;
        }
        break;
    case SNOWBALL_ACTOR_LIFTED: {
        ObjectPosition *target = &town_motion_state;
        s32 target_height;
        s32 base_height;

        position->velocity_x.v = (target->x.v - position->x.v) >> 1;
        position->velocity_y.v = (target->y.v - position->y.v) >> 1;
        target_height = target->z.v + devkit_view_reference_bounds.offset_z;
        base_height = position->z.v + WORLD_UNITS(8);
        position->velocity_z.v = (target_height - base_height) >> 1;
        old_minigame_add_motion_deltas_to_position(position);
        player->action_callback = old_minigame_update_actor_movement_and_interaction;
        if (--actor->timer <= 0) {
            player->action_callback = old_minigame_update_actor_movement_and_interaction;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            actor->state = SNOWBALL_ACTOR_CARRY_STAND;
        }
    } break;
    case SNOWBALL_ACTOR_CARRY_STAND:
    case SNOWBALL_ACTOR_CARRY_AIM:
    case SNOWBALL_ACTOR_CARRY_CURVE:
        position->x.v = town_motion_state.x.v;
        position->y.v = town_motion_state.y.v;
        position->z.v = town_motion_state.z.v + devkit_view_reference_bounds.offset_z + (-0x80000);
        if (work->pressed_buttons & PAD_CIRCLE) {
            if (town_motion_state.z.w.i == 0) {
                if (actor->state == SNOWBALL_ACTOR_CARRY_CURVE) {
                    launch_speed = 0x100000;
                    animation_descriptor = collection_actor_launch_frames;
                    sequence->speed = launch_speed;
                } else {
                    player->action_callback = old_minigame_update_actor_position_and_interaction;
                    position->velocity_z.v = WORLD_UNITS(16);
                }
            } else {
                player->action_callback = old_minigame_update_actor_movement_and_interaction;
            }
            if (actor->state == SNOWBALL_ACTOR_CARRY_CURVE) {
                old_minigame_SD_Call(AUDIO_SNOWBALL_ROLL);
            }
            sequence->flags &= ~TOWN_COLLECTION_IN_GUTTER;
            actor->state++;
        }
        break;
    case SNOWBALL_ACTOR_ROLL:
        velocity_component = (sequence->speed >> 12) * old_minigame_rsin(sequence->angle);
        position->velocity_x.v = velocity_component;
        velocity_component = ((0 - sequence->speed) >> 12) * old_minigame_rcos(sequence->angle);
        position->velocity_y.v = velocity_component;
        if (velocity_component > WORLD_UNITS(-4)) {
            position->velocity_y.v = WORLD_UNITS(-4);
        }
        sequence->angle -= sequence->curve_strength >> 4;
        if (position->z.v > 0) {
            sequence_flags = sequence->flags;
            if (!(sequence_flags & TOWN_COLLECTION_IN_GUTTER)) {
                sequence->flags = sequence_flags | TOWN_COLLECTION_IN_GUTTER;
                old_minigame_SD_Call(AUDIO_SNOWBALL_GUTTER);
            }
            x_before_clamp = position->x.v;
            position->z.v = WORLD_UNITS(32);
            if (x_before_clamp < WORLD_UNITS(1056)) {
                if (x_before_clamp >= WORLD_UNITS(960)) {
                    position->x.v = WORLD_UNITS(952);
                } else if (x_before_clamp <= WORLD_UNITS(896)) {
                    position->x.v = WORLD_UNITS(904);
                }
            } else if (x_before_clamp >= WORLD_UNITS(1216)) {
                position->x.v = WORLD_UNITS(1208);
            } else if (x_before_clamp <= WORLD_UNITS(1152)) {
                position->x.v = WORLD_UNITS(1160);
            }
            sequence->angle = (0 - sequence->angle) >> 1;
        }
        if (position->y.v <= WORLD_UNITS(480)) {
            old_minigame_SD_Call(AUDIO_SNOWBALL_STOP_ROLL);
            old_minigame_SD_Call(AUDIO_SNOWBALL_STOP_GUTTER);
            if (collection_round_item_counts[sequence->round_index] == SNOWBALL_TARGET_COUNT) {
                loop_index = 1;
                actor->flags |= SNOWBALL_PERFECT_ROUND;
                do {
                    spawned_object = old_minigame_allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT,
                                                                     &old_minigame_node_list);
                    if (spawned_object != NULL) {
                        follower_sprite = spawned_object->sprite;
                        old_minigame_register_node(spawned_object, old_minigame_project_sprite_chain);
                        follower_sprite->color.word = COLOR_NEUTRAL;
                        follower_sprite->scale_y = ONE;
                        follower_sprite->scale_x = ONE;
                        follower = NODE_BODY(spawned_object);
                        follower->timer = 120;
                        follower->source = position;
                        spawned_object->update_callback = old_snowball_update_follower;
                        old_minigame_select_sprite_source_entry(follower_sprite, collection_follower_sprite_frames,
                                                                (s16)(loop_index * 4));
                    }
                } while (--loop_index >= 0);
            } else {
                actor->flags &= ~SNOWBALL_PERFECT_ROUND;
            }
            animation_descriptor = collection_actor_round_end_frames;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            actor->timer = 20;
            actor->state = SNOWBALL_ACTOR_RETURN;
        }
        break;
    case SNOWBALL_ACTOR_RETURN:
        sprite_flags = sprite->flags;
        if ((sprite_flags & SPRITE_ANIM_DONE) && (actor->timer > 0)) {
            animation_descriptor = collection_actor_walk_frames;
            sprite->flags = sprite_flags | SPRITE_ANIM_PAUSED;
        }
        if (position->x.v > WORLD_UNITS(928)) {
            sprite->flags &= ~SPRITE_FLIP_X;
        } else {
            sprite->flags |= SPRITE_FLIP_X;
        }
        current_y = position->y.v;
        position->y.v = ((WORLD_UNITS(480) - current_y) >> 1) + current_y;
        if (--actor->timer == 0) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            current_x = position->x.v;
            if (current_x > WORLD_UNITS(936)) {
                position->velocity_x.v = WORLD_UNITS(-8);
            } else if (current_x < WORLD_UNITS(920)) {
                position->velocity_x.v = WORLD_UNITS(8);
            } else {
                animation_descriptor = collection_actor_stop_frames;
                position->velocity_x.v = 0;
                position->x.v = WORLD_UNITS(928);
            }
        }
        if (position->x.v >= WORLD_UNITS(956) && position->x.v <= WORLD_UNITS(1156)) {
            position->z.v = 0;
        } else {
            position->z.v = WORLD_UNITS(32);
        }
        home_dx = position->x.v - WORLD_UNITS(928);
        if (abs(home_dx) <= WORLD_UNITS(8)) {
            if (actor->timer < 0) {
                sequence->flags |= TOWN_COLLECTION_THROW_DONE;
                position->velocity_z.v = 0;
                position->velocity_y.v = 0;
                position->velocity_x.v = 0;
                actor->state = SNOWBALL_ACTOR_PLACE;
                break;
            }
        }
        break;
    case SNOWBALL_ACTOR_END:
        count_sum_or_color = 0;
        for (loop_index = SNOWBALL_LAST_ROUND; loop_index >= 0; loop_index--) {
            count_sum_or_color += collection_round_item_counts[loop_index];
        }
        if ((old_snowball_best_score < count_sum_or_color) || (count_sum_or_color == SNOWBALL_PERFECT_SCORE)) {
            old_snowball_best_score = count_sum_or_color;
            old_minigame_set_resident_bit(F_sbs12_pad12); /* a new best score, or all */
        } else {
            old_minigame_clear_resident_bit(F_sbs12_pad12);
        }
        animation_descriptor = collection_actor_walk_frames;
        position->velocity_y.v = WORLD_UNITS(8);
        actor->timer = 30;
        actor->state++;
    /* fallthrough */
    case SNOWBALL_ACTOR_HOP_1:
    case SNOWBALL_ACTOR_HOP_2:
        if (--actor->timer <= 0) {
            position->velocity_y.v = 0;
            position->velocity_z.v = WORLD_UNITS(-16);
            actor->state++;
        }
        break;
    case SNOWBALL_ACTOR_IN_AIR_1:
    case SNOWBALL_ACTOR_IN_AIR_2:
        position->velocity_z.v += WORLD_UNITS(2);
        if (position->z.v >= WORLD_UNITS(32)) {
            position->z.v = WORLD_UNITS(32);
            position->velocity_z.v = 0;
            actor->state++;
        }
        break;
    case SNOWBALL_ACTOR_TURN_1:
        animation_descriptor = collection_actor_turn_frames;
        actor->state++;
        break;
    case SNOWBALL_ACTOR_TURN_2:
        animation_descriptor = collection_actor_stop_frames;
        actor->state++;
        break;
    case SNOWBALL_ACTOR_TURN_3:
        animation_descriptor = collection_actor_advance_frames;
        actor->state++;
        break;
    case SNOWBALL_ACTOR_FADE_BEGIN:
        count_sum_or_color = COLOR_BRIGHT_GRAY;
        position->velocity_y.v = WORLD_UNITS(-8);
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->color.word = count_sum_or_color;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        animation_descriptor = collection_actor_fadeout_frames;
        actor->state++;
        break;
    case SNOWBALL_ACTOR_FADE:
        sprite->color.word += 0xFFF7F7F8;
        if (sprite->color.c.r < 0x11U) {
            actor->state++;
        }
        break;
    case SNOWBALL_ACTOR_REMOVE:
        old_minigame_unlink_scene_list_node(&actor->scene);
        NODE_SET_REMOVE(actor);
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    if (animation_descriptor != NULL) {
        old_minigame_select_sprite_source_entry(sprite, animation_descriptor, 0);
    }
}
