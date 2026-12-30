
struct ObjectPosition;
#include "dungeon/player/actor_sprite_sources.h"
#include "common.h"
#include "slus.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Runs the player's frog attack: a leap forward, a weak strike (none for a special attack) and the return to the tile
 * center, then returns control. */
void update_player_frog_attack(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 dir_offset;
    s32 dir_y;
    ActorRecord *target;

    switch (player->actor.action_phase) {
    case FROG_ATTACK_LEAP:
        start_camera_tracking_if_near(NODE_HEADER(actor), motion, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        sprite->frameTable = player_frog_jump_direction_frames;
        select_record_entry_and_value(sprite,
                                      player_frog_jump_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        dir_offset = FACING_DIRECTION(actor->creature.facing);
        motion->velocity_x.v = (dir_step_x[dir_offset] << 17);
        dir_y = dir_step_y[dir_offset];
        motion->velocity_z.v = WORLD_UNITS(-81) / 4;
        motion->velocity_y.v = (dir_y << 17);
        player->actor.action_timer = 3;
        player->actor.action_state_flags &= ~ACTION_NO_GRAVITY;
        player->actor.action_phase++;
        return;
    case FROG_ATTACK_STRIKE:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            player->actor.action_timer = 0;
        } else {
            player->actor.action_timer--;
        }
        if (player->actor.action_timer == 0) {
            if (player->special_attack == PLAYER_ATTACK_NORMAL) {
                actor->creature.attack_power = 1;
                if (resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing,
                                                      ATTACK_ADJACENT_TILE) == NULL) {
                    target = actor->creature.target;
                    if (target != NULL) {
                        actor->creature.target = NULL;
                        target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
                        NODE_HEADER(target)->sprite->color.word = COLOR_NEUTRAL;
                    }
                }
            }
        }
        if (player->actor.action_timer <= 0) {
            if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                sprite->frameTable = player_frog_direction_frames;
                select_record_entry_and_value(sprite,
                                              player_frog_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
                player->actor.action_phase++;
            }
        }
    /* fallthrough */
    case FROG_ATTACK_LAND:
        if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite->frameTable = player_frog_direction_frames;
        select_record_entry_and_value(sprite,
                                      player_frog_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        player->actor.action_phase = FROG_ATTACK_RECOVER;
        return;
    case FROG_ATTACK_RECOVER:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        player->actor.action_timer = 2;
        motion->velocity_x.v =
            (s32)(distance_to_tile_center(sprite->tile_x, motion->x.w.i) * 0x10000U) / player->actor.action_timer;
        motion->velocity_y.v =
            (s32)(distance_to_tile_center(sprite->tile_y, motion->y.w.i) * 0x10000U) / player->actor.action_timer;
        player->actor.action_phase++;
        return;
    case FROG_ATTACK_RETURN:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        player->actor.action_callback.player_handler = &update_actor_commands_and_facing;
        g_dungeon_status.active_actor = NULL;
        player->actor.action_timer = 0;
        return;
    }
}
