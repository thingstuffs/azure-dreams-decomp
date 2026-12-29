#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/player/position.h"
#include "sdk/libgte.h"
#include "dungeon/actor.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/floor_flags.h"



/* The player's recoil from a hit: applies the damage and slides back, then returns to input; at 0 HP starts the
 * defeat unless the floor leaves 1 HP. PLAYER_DAMAGE_REACTION_DUE restarts the reaction. */
void update_player_recoil(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 frames_left;
    s32 pos_y;
    s32 pos_x;
    u32 velocity_x;
    u8 *anim_table;
    u8 *frames;

    if (player->actor.action_phase == 0) {
        apply_actor_hp_delta(actor);
        player->actor.action_phase++;
        motion->velocity_x.v = rcos(actor->creature.movement_facing) << 9;
        motion->velocity_y.v = rsin(actor->creature.movement_facing) << 9;
        player->actor.action_timer = 0xC;
    }
    if (player->damage_reaction_flags & PLAYER_DAMAGE_REACTION_DUE) {
        begin_player_damage_reaction(player, motion, sprite, actor);
        return;
    }
    if ((sprite->frameTable == player_damage_frames_2)
        && (sprite->flags & SPRITE_ANIM_DONE)) {
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            frames = sprite->frameTable;
            set_sprite_animation_frame(sprite, frames[VIEW_DIRECTION(actor->creature.facing)], 0, PLAYER_SPRITE_SLOT);
        }
    }
    frames_left = player->actor.action_timer;
    if (frames_left > 0) {
        pos_x = motion->x.v;
        pos_y = motion->y.v;
        motion->x.v = pos_x + (((((sprite->tile_x << TILE_SHIFT) + TILE_SIZE / 2)
            << 0x10) - pos_x) / frames_left);
        motion->y.v = pos_y + (((((sprite->tile_y << TILE_SHIFT) + TILE_SIZE / 2)
            << 0x10) - pos_y) / player->actor.action_timer);
        velocity_x = motion->velocity_x.v;
        motion->velocity_x.v = (s32) (velocity_x + (velocity_x >> 0x1F)) >> 1;
        motion->velocity_y.v /= 2;
        player->actor.action_timer--;
        if (player->actor.action_timer == 0) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        }
    }
    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        anim_table = player_wait_frames;
        sprite->frameTable = anim_table;
        set_sprite_animation_frame(sprite, anim_table[VIEW_DIRECTION(actor->creature.facing)], 0, PLAYER_SPRITE_SLOT);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        if (actor->creature.hp == 0) {
            if (dungeon_floor_flags & FLOOR_PLAYER_SURVIVES) {
                actor->creature.hp = 1;
            } else {
                actor->creature.hp = 0;
                begin_player_defeat(&player->actor, motion, sprite, actor);
                return;
            }
        }
        player->actor.action_timer = 8;
        player->actor.action_callback.player_handler = handle_player_input;
    }
}

