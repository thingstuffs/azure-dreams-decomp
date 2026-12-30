#include "dungeon/actor/effect/create_item_render_object_api.h"
#include "dungeon/level/tile_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/actor.h"
#include "dungeon/monster/golem.h"
#include "dungeon/monster/viper/effect.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/monster/viper.h"
#include "dungeon/monster/turn_dispatch.h"
#include "dungeon/data.h"

#include "dungeon/actor/effect.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_action_flags.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the egg theft. */
enum ViperEggGrabPhase {
    VIPER_EGG_GRAB_TAKE = 0, /* take the egg on the tile ahead, if there is one, and start the lunge; off screen go to RETURN */
    VIPER_EGG_GRAB_LUNGE = 1, /* lunge until the end of the frames, then stand for ten ticks */
    VIPER_EGG_GRAB_HOLD = 2, /* wait for the end of the next frames and twelve ticks more */
    VIPER_EGG_GRAB_RETURN = 3, /* return to the start, spend MP, give control back */
};

/* Viper lunges at the tile ahead and back. An item there is taken only if it is an egg. The lunge deals no damage and no
 * poison. */
void update_viper_egg_grab(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction_or_distance;
    s32 index;
    DungeonItemEntry *floor_item;
    DungeonItemEntry *floor_items;
    DungeonItemPosition *tile;
    DungeonItemPosition *tiles;
    ObjectNodeHeader *spawned;
    ViperTimedEffectBody *body;
    s32 distance;

    switch (entity->action_phase) {
    case VIPER_EGG_GRAB_TAKE:
        direction_or_distance = FACING_DIRECTION(actor->creature.facing);
        entity->tail.scratch.viper.origin_x = motion->x.w.i;
        entity->tail.scratch.viper.origin_y = motion->y.w.i;
        index = find_floor_item_at_tile_and_height(sprite->tile_x + dir_step_x[direction_or_distance],
                                                   sprite->tile_y + dir_step_y[direction_or_distance],
                                                   actor->creature.ground_height);
        floor_items = dungeon_ground_items;
        floor_item = &floor_items[index];
        if (floor_item->kind == ITEM_KIND_EGG) {
            actor->creature.carried_item = *floor_item;
            tiles = dungeon_ground_item_positions;
            tile = &tiles[index];
            spawned = create_item_render_object(&NODE_HEADER(entity)->next, floor_item,
                                                (tile->x << TILE_SHIFT) | TILE_SIZE / 2,
                                                (tile->y << TILE_SHIFT) | TILE_SIZE / 2, motion->z.w.i);
            if (spawned != NULL) {
                spawned->update_callback = update_viper_swallowed_egg;
                body = NODE_BODY(spawned);
                body->state = VIPER_SWALLOW_BEGIN;
            }
            floor_item->subtype = 0;
            floor_item->kind = ITEM_KIND_NONE;
            update_map_cell_flags_with_item_limit(tile->x, tile->y, TILE_HAS_ITEM);
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            entity->action_phase = VIPER_EGG_GRAB_RETURN;
            entity->action_timer = 0;
            break;
        }
        motion->velocity_x.v = (dir_step_x[direction_or_distance] << 16) + (dir_step_x[direction_or_distance] << 15);
        motion->velocity_y.v = (dir_step_y[direction_or_distance] << 16) + (dir_step_y[direction_or_distance] << 15);
        SELECT_VIEW_FRAMES(sprite, viper_egg_grab_direction_frames, actor->creature.facing);
        play_sound_if_enabled(AUDIO_FEED_OR_GRAB);
        entity->action_timer = 2000;
        entity->action_phase++;
        break;

    case VIPER_EGG_GRAB_LUNGE:
        if ((sprite->flags & SPRITE_ANIM_DONE) && entity->action_timer >= 1001) {
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            entity->action_timer = 10;
        }
        entity->action_timer--;
        if (entity->action_timer >= 0) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, viper_egg_grab_hold_direction_frames, actor->creature.facing);
        entity->action_timer = 2000;
        entity->action_phase++;
        break;

    case VIPER_EGG_GRAB_HOLD:
        if ((sprite->flags & SPRITE_ANIM_DONE) && entity->action_timer >= 1001) {
            entity->action_timer = 12;
        }
        entity->action_timer--;
        if (entity->action_timer >= 0) {
            break;
        }
        index = FACING_DIRECTION(actor->creature.facing);
        motion->velocity_x.v = -dir_step_x[index] << 16;
        motion->velocity_y.v = -dir_step_y[index] << 16;
        SELECT_VIEW_FRAMES(sprite, viper_egg_grab_return_frames, actor->creature.facing);
        direction_or_distance = abs(entity->tail.scratch.viper.origin_y - motion->y.w.i);
        distance = abs(entity->tail.scratch.viper.origin_x - motion->x.w.i);
        if (distance < direction_or_distance) {
            distance = direction_or_distance;
        }
        entity->action_timer = distance;
        entity->action_phase++;
        break;

    case VIPER_EGG_GRAB_RETURN:
        entity->action_timer--;
        if (entity->action_timer > 0) {
            break;
        }
        motion->x.v = entity->tail.scratch.viper.origin_x << 16;
        motion->y.v = entity->tail.scratch.viper.origin_y << 16;
        motion->velocity_x.v = motion->velocity_y.v = 0;
        spend_actor_mp(actor, MP_POINTS(1));
        entity->action_callback.handler = dispatch_monster_actions_with_special;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        break;
    }
}
