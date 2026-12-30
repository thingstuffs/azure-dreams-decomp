#include "dungeon/player/saved_held_item_data.h"
#include "shared/game_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "dungeon/player.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/player/held_item_kind_data.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"

/* Advance the entity action through its motion, animation, and linked-child effects. */
void update_player_jump(PlayerRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 throw_distance;
    s32 entity_flags;
    s32 direction;
    ActorRecord *child;
    SpriteFrameState *anim_sprite;
    u8 *frames;

    switch (action->actor.action_phase) {
    case PLAYER_JUMP_TAKE_OFF:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            motion->velocity_z.v = WORLD_UNITS(-22);
            if (entity->creature.state_flags & ACTOR_CARRYING) {
                sprite->frameTable = player_carry_jump_direction_frames;
            } else {
                sprite->frameTable = player_jump_direction_frames;
            }
            anim_sprite = sprite;
            direction = VIEW_DIRECTION(entity->creature.facing);
            frames = anim_sprite->frameTable;
            set_sprite_animation_frame(anim_sprite, frames[direction], 0, PLAYER_SPRITE_SLOT);
            action->actor.action_phase++;
        }
        return;
    case PLAYER_JUMP_AIRBORNE:
        action->actor.action_timer++;
        if ((action->actor.action_work.player.input_flags & PLAYER_ON_GROUND) && (action->actor.action_timer >= 4)) {
            u8 *animations;
            s32 update_direction;

            motion->velocity_z.v = 0;
            if (entity->creature.state_flags & ACTOR_CARRYING) {
                action->actor.action_callback.player_handler = handle_carrying_player_input;
            } else {
                anim_sprite = sprite;
                animations = player_throw_followup_frames;
                anim_sprite->frameTable = animations;
                update_direction = VIEW_DIRECTION(entity->creature.facing);
                set_sprite_animation_frame(anim_sprite, animations[update_direction], 0, PLAYER_SPRITE_SLOT);
            }
            action->actor.action_phase++;
            return;
        }

        if ((entity->creature.state_flags & (ACTOR_THROW_ACTIVE | ACTOR_CARRYING)) == ACTOR_CARRYING) {
            if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
                throw_distance = measure_distance_and_check_barong_catch(entity->creature.facing, motion, sprite,
                                                                         PLAYER_THROW_SCAN_TILES);
                if (throw_distance != 0) {
                    s32 held_item_word;

                    child = action->carried_or_pushed_object;
                    child->creature.state_flags |= ACTOR_THROW_ACTIVE;
                    entity->creature.state_flags |= ACTOR_THROW_ACTIVE;
                    action->carried_or_pushed_object->creature.action_param = throw_distance;
                    action->carried_or_pushed_object->creature.accuracy = 0x78;
                    action->carried_or_pushed_object->creature.attack_bonus = 2;
                    append_packed_action_record(entity, LOG_ACTION_JUMP_OR_THROW, action->actor.action_timer, 0);

                    entity->creature.state_flags &= ~ACTOR_CARRYING;
                    held_item_word = *(s32 *)&held_item_record;
                    CLEAR_ITEM_ENTRY(&held_item_record);
                    g_dungeon_status.activity_counts.parts.pending_action_count++;
                    sprite->frameTable = player_throw_release_direction_frames;
                    *(s32 *)&saved_held_item = held_item_word;
                    set_sprite_animation_frame(
                        sprite, player_throw_release_direction_frames[VIEW_DIRECTION(entity->creature.facing)],
                        PLAYER_THROW_RELEASE_FRAME, PLAYER_SPRITE_SLOT);
                    play_sound_if_enabled(AUDIO_THROW);
                    return;
                }
            }
        }
        return;
    case PLAYER_JUMP_RECOVER:
        anim_sprite = sprite;
        if ((anim_sprite->flags & SPRITE_ANIM_DONE) &&
            ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0)) {
            entity_flags = entity->creature.state_flags;
            if (entity_flags & ACTOR_THROW_ACTIVE) {
                entity->creature.state_flags = entity_flags & ~ACTOR_THROW_ACTIVE;
                g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
                advance_party_turn_fractions(entity->creature.next_actor_header);
                advance_non_party_turn_fractions(entity->creature.next_actor_header);
            }
            action->actor.action_callback.player_handler = handle_player_input;
        }
    }
}
