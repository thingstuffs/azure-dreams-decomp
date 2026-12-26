#include "dungeon/player/held_item_kind_data.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/player/saved_held_item_data.h"
#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/player.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"






/* Advances an actor's action state, updating linked-object flags and directional animation. */
void update_throw_carried_object(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *entity) {
    s32 direction;
    s16 action_result;
    SpriteFrameState *init_anim;
    s32 init_entry;
    u8 *frames;

    switch (player->actor.action_phase) {
    case PLAYER_THROW_JUMP:
        init_anim = animation;
        motion->velocity_z.v = WORLD_UNITS(-22);
        init_anim->frameTable = player_throw_frame_set;

        init_entry = VIEW_DIRECTION(entity->facing);
        set_sprite_animation_frame(init_anim, player_throw_frame_set[init_entry], 0, 1);
        player->actor.action_phase++;
        return;

    case PLAYER_THROW_RELEASE:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }

        action_result = measure_directional_stopping_distance(entity->facing, motion, animation, 8);
        if (action_result == 0) {
            player->actor.action_phase++;
            return;
        }
        player->carried_or_pushed_object->flags1C |= ACTOR_THROW_ACTIVE;
        player->carried_or_pushed_object->action_param = action_result;
        player->carried_or_pushed_object->accuracy = 0x78;
        player->carried_or_pushed_object->attack_bonus = 2;
        entity->flags1C &= ~ACTOR_CARRYING;
        saved_held_item_word = *(s32 *)&held_item_record;
        *(s32 *)&held_item_record = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        animation->frameTable = player_jump_frame_set;
        set_sprite_animation_frame(animation, player_jump_frame_set[VIEW_DIRECTION(entity->facing)], 5, 1);
        player->actor.action_phase++;
        return;

    case PLAYER_THROW_LAND:
        {
            s32 next_entry;
            SpriteFrameState *next_anim;

            if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
                return;
            }
            motion->velocity_z.v = 0;
            next_anim = animation;
            if (entity->flags1C & ACTOR_CARRYING) {
                player->actor.action_phase++;
                return;
            }
            next_anim->frameTable = player_throw_followup_frames;

            next_entry = VIEW_DIRECTION(entity->facing);
            set_sprite_animation_frame(next_anim, player_throw_followup_frames[next_entry], 0, 1);
            player->actor.action_phase++;
            return;
        }

    case PLAYER_THROW_FINISH:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        process_unflagged_linked_entries_alt(entity->next_actor_header);
        process_unflagged_linked_entries(entity->next_actor_header);
        if (entity->flags1C & ACTOR_CARRYING) {
            player->actor.action_callback.player_handler = handle_carrying_player_input;
            animation->frameTable = player_carry_frames;
        } else {
            player->actor.action_callback.player_handler = handle_player_input;
            animation->frameTable = player_wait_frames;
        }
        direction = VIEW_DIRECTION(entity->facing);
        frames = animation->frameTable;
        set_sprite_animation_frame(animation, frames[direction], 0, 1);
        player->actor.action_phase++;
    }
}
