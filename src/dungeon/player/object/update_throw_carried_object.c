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

/* Runs the player's throw: jumps, throws the carried object if the path allows, lands, then ends the turn's action
 * and gives back control, with or without the object. */
void update_throw_carried_object(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *animation,
                                 ActorRecord *entity) {
    s32 direction;
    s16 throw_distance;
    SpriteFrameState *init_anim;
    s32 init_entry;
    u8 *frames;

    switch (player->actor.action_phase) {
    case PLAYER_THROW_JUMP:
        init_anim = animation;
        motion->velocity_z.v = WORLD_UNITS(-22);
        init_anim->frameTable = player_carry_jump_direction_frames;

        init_entry = VIEW_DIRECTION(entity->creature.facing);
        set_sprite_animation_frame(init_anim, player_carry_jump_direction_frames[init_entry], 0, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        return;

    case PLAYER_THROW_RELEASE:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }

        throw_distance = measure_distance_and_check_barong_catch(entity->creature.facing, motion, animation,
                                                                 PLAYER_THROW_SCAN_TILES);
        if (throw_distance == 0) {
            player->actor.action_phase++;
            return;
        }
        player->carried_or_pushed_object->creature.state_flags |= ACTOR_THROW_ACTIVE;
        player->carried_or_pushed_object->creature.action_param = throw_distance;
        player->carried_or_pushed_object->creature.accuracy = 0x78;
        player->carried_or_pushed_object->creature.attack_bonus = 2;
        entity->creature.state_flags &= ~ACTOR_CARRYING;
        *(s32 *)&saved_held_item = *(s32 *)&held_item_record;
        CLEAR_ITEM_ENTRY(&held_item_record);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        animation->frameTable = player_throw_release_direction_frames;
        set_sprite_animation_frame(animation,
                                   player_throw_release_direction_frames[VIEW_DIRECTION(entity->creature.facing)],
                                   PLAYER_THROW_RELEASE_FRAME, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        return;

    case PLAYER_THROW_LAND: {
        s32 next_entry;
        SpriteFrameState *next_anim;

        if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
            return;
        }
        motion->velocity_z.v = 0;
        next_anim = animation;
        if (entity->creature.state_flags & ACTOR_CARRYING) {
            player->actor.action_phase++;
            return;
        }
        next_anim->frameTable = player_throw_followup_frames;

        next_entry = VIEW_DIRECTION(entity->creature.facing);
        set_sprite_animation_frame(next_anim, player_throw_followup_frames[next_entry], 0, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        return;
    }

    case PLAYER_THROW_FINISH:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        advance_party_turn_fractions(entity->creature.next_actor_header);
        advance_non_party_turn_fractions(entity->creature.next_actor_header);
        if (entity->creature.state_flags & ACTOR_CARRYING) {
            player->actor.action_callback.player_handler = handle_carrying_player_input;
            animation->frameTable = player_carry_frames;
        } else {
            player->actor.action_callback.player_handler = handle_player_input;
            animation->frameTable = player_wait_frames;
        }
        direction = VIEW_DIRECTION(entity->creature.facing);
        frames = animation->frameTable;
        set_sprite_animation_frame(animation, frames[direction], 0, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
    }
}
