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


#line 1 "a"


/* Updates the timed effect state, entity flags, and directional animation. */
void update_lift_object(PlayerRecord *effect_state, ObjectPosition *unused_position, SpriteFrameState *animation, PlayerRecord *owner) {
    void *effect_id;
    s8 *message_text;
    ActorRecord *message_actor;
    u8 *effect_result;
    u8 state;
    SpriteFrameState *target;

    if (effect_state->carried_or_pushed_object != 0) {
        if (!(animation->flags & SPRITE_ANIM_DONE)) {
            return;
        }

        state = effect_state->actor.action_phase;
        if (state == 0) {
            SpriteFrameState *effect_target;
            ActorRecord *carried;
            s32 entity_flags;
            s16 wait_roll;

            lift_jitter_offsets[0] = 0;
            lift_jitter_offsets[1] = 0;
            carried = effect_state->carried_or_pushed_object;
            entity_flags = carried->creature.state_flags;
            effect_target = animation;
            if (!(entity_flags & ACTOR_PLAYER_SIDE)) {
                if (!(entity_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY))) {
                    wait_roll = random_dungeon_range_16(0, 0x10);
                    effect_target = animation;
                    if (wait_roll < 6) {
                        effect_state->actor.action_timer = 0x10;
                        effect_state->actor.action_phase++;
                        return;
                    }
                }
            }
            effect_state->actor.action_callback.player_handler = handle_carrying_player_input;
            effect_target->frameTable = player_carry_frames;
            set_sprite_animation_frame(effect_target,
                player_carry_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
                0, 1);
            return;
        }

        if (state == 1) {
            ActorRecord *entity;
            s32 saved_global;

            lift_jitter_offsets[0] = (rand() & 0xF) - 8;
            lift_jitter_offsets[1] = (rand() & 0xF) - 8;
            effect_state->actor.action_timer--;
            if (effect_state->actor.action_timer > 0) {
                return;
            }
            play_sound_if_enabled(0x510);
            display_message_after_actor_name(effect_state->carried_or_pushed_object, dungeon_lift_object_dislike_tail_message);

            entity = effect_state->carried_or_pushed_object;
            saved_global = *(s32 *)&held_item_record;
            CLEAR_ITEM_ENTRY(&held_item_record);
            entity->creature.state_flags &= ~ACTOR_LIFTED;
            saved_held_item_word = saved_global;
            owner->actor.creature.state_flags &= ~ACTOR_CARRYING;
            effect_state->actor.action_phase++;
            return;
        }

        g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        advance_party_turn_fractions(owner->actor.creature.next_actor_header);
        advance_non_party_turn_fractions(owner->actor.creature.next_actor_header);
        target = animation;
        effect_state->actor.action_callback.player_handler = handle_player_input;
        target->frameTable = player_wait_frames;
        set_sprite_animation_frame(target,
            player_wait_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
            0, 1);
        return;
    }

    state = effect_state->actor.action_phase;
    if (state == 0) {
        if (animation->frame_index < 2) {
            return;
        }
        animation->flags |= SPRITE_ANIM_PAUSED;
        effect_state->actor.action_timer = 0x10;
        effect_state->actor.action_phase++;
        return;
    }

    effect_state->actor.action_timer--;
    if (effect_state->actor.action_timer > 0) {
        return;
    }
    animation->flags &= ~SPRITE_ANIM_PAUSED;
    play_sound_if_enabled(AUDIO_REFUSED);

    effect_result = get_unused_text_buffer();
    message_actor = effect_state->message_actor;
    effect_id = effect_result;
    effect_result = append_entity_display_text(message_actor, effect_id);
    message_text = effect_id;
    clear_byte_and_advance(expand_text_control_codes(dungeon_lift_object_too_heavy_tail_message, effect_result));
    display_text_with_fullwidth_adjustment(message_text);
    target = animation;
    effect_state->actor.action_callback.player_handler = handle_player_input;
    target->frameTable = player_wait_frames;
    set_sprite_animation_frame(target,
        player_wait_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
        0, 1);
}
