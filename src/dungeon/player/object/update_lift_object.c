#include "dungeon/player/held_item_kind_data.h"
#include "dungeon/player/saved_held_item_data.h"
#include "dungeon/item/message.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/system.h"
#include "dungeon/globals.h"

#include "dungeon/system/random_range.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/player/action_handlers_data.h"

/* The failed lift pauses when the sprite reaches the strain pose. */
#define LIFT_STRAIN_FRAME 2 /* Freeze the lift animation at the strained pose before the too-heavy message */

/* Finishes the player's lift: goes on to carrying, or lets a struggling creature break free; with nothing lifted,
 * says it is too heavy. */
void update_lift_object(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *animation,
                        PlayerRecord *owner) {
    void *message_start;
    s8 *message_text;
    ActorRecord *message_actor;
    u8 *text_cursor;
    u8 state;
    SpriteFrameState *player_sprite;

    if (player->carried_or_pushed_object != NULL) {
        if (!(animation->flags & SPRITE_ANIM_DONE)) {
            return;
        }

        state = player->actor.action_phase;
        if (state == PLAYER_LIFT_BEGIN) {
            SpriteFrameState *sprite_alias;
            ActorRecord *carried;
            s32 entity_flags;
            s16 wait_roll;

            lift_jitter_offsets[0] = 0;
            lift_jitter_offsets[1] = 0;
            carried = player->carried_or_pushed_object;
            entity_flags = carried->creature.state_flags;
            sprite_alias = animation;
            if (!(entity_flags & ACTOR_PLAYER_SIDE)) {
                if (!(entity_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY))) {
                    wait_roll = random_dungeon_range_16(0, 0x10);
                    sprite_alias = animation;
                    if (wait_roll < 6) {
                        player->actor.action_timer = 16;
                        player->actor.action_phase++;
                        return;
                    }
                }
            }
            player->actor.action_callback.player_handler = handle_carrying_player_input;
            sprite_alias->frameTable = player_carry_frames;
            set_sprite_animation_frame(sprite_alias,
                                       player_carry_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
                                       0, PLAYER_SPRITE_SLOT);
            return;
        }

        if (state == PLAYER_LIFT_STRUGGLE) {
            ActorRecord *entity;
            s32 held_item_word;

            lift_jitter_offsets[0] = (rand() & 0xF) - 8;
            lift_jitter_offsets[1] = (rand() & 0xF) - 8;
            player->actor.action_timer--;
            if (player->actor.action_timer > 0) {
                return;
            }
            play_sound_if_enabled(AUDIO_ATTACK_OR_REACTION);
            display_message_after_actor_name(player->carried_or_pushed_object,
                                             dungeon_lift_object_dislike_tail_message);

            entity = player->carried_or_pushed_object;
            held_item_word = *(s32 *)&held_item_record;
            CLEAR_ITEM_ENTRY(&held_item_record);
            entity->creature.state_flags &= ~ACTOR_LIFTED;
            *(s32 *)&saved_held_item = held_item_word;
            owner->actor.creature.state_flags &= ~ACTOR_CARRYING;
            player->actor.action_phase++;
            return;
        }

        g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        advance_party_turn_fractions(owner->actor.creature.next_actor_header);
        advance_non_party_turn_fractions(owner->actor.creature.next_actor_header);
        player_sprite = animation;
        player->actor.action_callback.player_handler = handle_player_input;
        player_sprite->frameTable = player_wait_frames;
        set_sprite_animation_frame(player_sprite,
                                   player_wait_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
                                   0, PLAYER_SPRITE_SLOT);
        return;
    }

    state = player->actor.action_phase;
    if (state == PLAYER_LIFT_BEGIN) {
        if (animation->frame_index < LIFT_STRAIN_FRAME) {
            return;
        }
        animation->flags |= SPRITE_ANIM_PAUSED;
        player->actor.action_timer = 16;
        player->actor.action_phase++;
        return;
    }

    player->actor.action_timer--;
    if (player->actor.action_timer > 0) {
        return;
    }
    animation->flags &= ~SPRITE_ANIM_PAUSED;
    play_sound_if_enabled(AUDIO_REFUSED);

    text_cursor = get_unused_text_buffer();
    message_actor = player->message_actor;
    message_start = text_cursor;
    text_cursor = append_entity_display_text(message_actor, message_start);
    message_text = message_start;
    clear_byte_and_advance(expand_text_control_codes(dungeon_lift_object_too_heavy_tail_message, text_cursor));
    display_text_with_fullwidth_adjustment(message_text);
    player_sprite = animation;
    player->actor.action_callback.player_handler = handle_player_input;
    player_sprite->frameTable = player_wait_frames;
    set_sprite_animation_frame(player_sprite,
                               player_wait_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
                               0, PLAYER_SPRITE_SLOT);
}
