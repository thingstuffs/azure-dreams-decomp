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
#include "dungeon/data.h"





extern s32 find_floor_item_at_world_position(s16, s16, s16); /* Unprototyped: this call retains its local argument widths */
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

/* Moves the entity forward, then returns it to its saved position and restores its callback. */
void update_viper_item_grab(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *effect, ActorRecord *actor)
{
    s32 direction;
    s32 index;
    DungeonItemEntry *record;
    DungeonItemEntry *records;
    DungeonItemPosition *tile;
    DungeonItemPosition *tiles;
    ObjectNodeHeader *spawned;
    ViperTimedEffectBody *body;
    s32 distance;

    switch (entity->action_phase) {
    case 0:
        direction = (actor->facing >> 9) & 7;
        entity->tail.scratch.viper.origin_x = motion->x.w.i;
        entity->tail.scratch.viper.origin_y = motion->y.w.i;
        index = (s16)find_floor_item_at_world_position(effect->tile_x + dir_step_x[direction],
                                   effect->tile_y + dir_step_y[direction], actor->ground_height);
        records = dungeon_ground_items;
        record = &records[index];
        if (record->kind == 0x12) {
            actor->carried_item = *record;
            tiles = dungeon_ground_item_positions;
            tile = &tiles[index];
            spawned = create_item_render_object(NODE_HEADER(entity), record, (tile->x << 6) | 0x20,
                                    (tile->y << 6) | 0x20, motion->z.w.i);
            if (spawned != 0) {
                spawned->update_callback = update_timed_effect_size_and_position;
                body = NODE_BODY(spawned);
                body->state = 0;
            }
            record->subtype = 0;
            record->kind = 0;
            update_map_cell_flags_with_item_limit(tile->x, tile->y, TILE_HAS_ITEM);
        }
        if (effect->flags & 0x8000) {
            entity->action_phase = 3;
            entity->action_timer = 0;
            break;
        }
        motion->velocity_x.v = (dir_step_x[direction] << 16) + (dir_step_x[direction] << 15);
        motion->velocity_y.v = (dir_step_y[direction] << 16) + (dir_step_y[direction] << 15);
        effect->frameTable = viper_frame_set_1;
        select_sprite_entry(effect, viper_frame_set_1[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        play_sound_if_enabled(0x51E);
        entity->action_timer = 2000;
        entity->action_phase++;
        break;

    case 1:
        if ((effect->flags & 0x6000) && entity->action_timer >= 1001) {
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            entity->action_timer = 10;
        }
        entity->action_timer--;
        if (entity->action_timer >= 0) {
            break;
        }
        effect->frameTable = viper_frame_set_5;
        select_sprite_entry(effect, viper_frame_set_5[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        entity->action_timer = 2000;
        entity->action_phase++;
        break;

    case 2:
        if ((effect->flags & 0x6000) && entity->action_timer >= 1001) {
            entity->action_timer = 12;
        }
        entity->action_timer--;
        if (entity->action_timer >= 0) {
            break;
        }
        index = (actor->facing >> 9) & 7;
        motion->velocity_x.v = -dir_step_x[index] << 16;
        motion->velocity_y.v = -dir_step_y[index] << 16;
        effect->frameTable = viper_item_grab_return_frames;
        select_sprite_entry(effect, viper_item_grab_return_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        direction = abs(entity->tail.scratch.viper.origin_y - motion->y.w.i);
        distance = abs(entity->tail.scratch.viper.origin_x - motion->x.w.i);
        if (distance < direction) {
            distance = direction;
        }
        entity->action_timer = distance;
        entity->action_phase++;
        break;

    case 3:
        entity->action_timer--;
        if (entity->action_timer > 0) {
            break;
        }
        motion->x.v = entity->tail.scratch.viper.origin_x << 16;
        motion->y.v = entity->tail.scratch.viper.origin_y << 16;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        spend_actor_mp(actor, 0x100);
        entity->unk_8C.handler = func_80170E94;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= 0x7FFF;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        break;
    }
}
