#include "dungeon/monster/u_boat_frames.h"
#include "dungeon/monster/dragon/display_orientation.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/barong.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/monster/u_boat.h"
#include "engine/entity.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

extern s32 check_movement_clearance_and_height(u32, void *, void *, s16);
#include "dungeon/item/position.h"
#include "dungeon/actor/state_ids.h"

/* Advance the entity along its path and update its movement state. */
void advance_aura_actor_turn_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 tile_flags;
    s32 direction;
    s16 move_result;
    s32 effect_status;
    s16 old_x_early;
    s16 old_x;
    s16 old_y;
    s32 step_count;

    if ((((s8)actor->movement_queue_state) > 0) &&
        ((s32)actor->movement_queue_state > actor->action_param)) {
        if ((body->tail.scratch.u_boat.aura_active == 0) &&
            (sprite->frameTable != uboat_default_frames)) {
            sprite->frameTable = uboat_default_frames;
            select_sprite_entry(sprite,
                uboat_default_frames[VIEW_DIRECTION(actor->facing)],
                0);
            if (body->tail.scratch.u_boat.state == 0) {
                create_owner_linked_directional_object(body, position, sprite);
            }
        }
        old_x_early = sprite->tile_x;
        old_y = sprite->tile_y;
        effect_status = get_entity_effect_value(actor, STATUS_NO_TILE_OCCUPANCY);
        old_x = old_x_early;
        if ((s16)effect_status == 0) {
            s32 tile_x;
            s32 tile_y;
            s32 flags;
            s32 mode;

            tile_x = old_x;
            mode = 0x3000;
            flags = actor->flags1C;
            tile_y = old_y;
            if (flags & ACTOR_PLAYER_SIDE) {
                mode = 0x300;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, mode);
        }
        direction = get_rounded_facing_and_rounding_flag(old_x, old_y,
            actor->path_x[actor->action_param],
            actor->path_y[actor->action_param],
            &body->action_state_flags);
        move_result = check_movement_clearance_and_height((s16)direction, sprite, actor, 0x20);
        sprite->tile_x = actor->path_x[actor->action_param];
        sprite->tile_y = actor->path_y[actor->action_param];
        actor->action_param++;
        if ((s16)effect_status == 0) {
            s32 new_x;
            s32 new_y;

            tile_flags = 0x3000;
            new_x = sprite->tile_x;
            new_y = sprite->tile_y;
            if (actor->flags1C & ACTOR_PLAYER_SIDE) {
                tile_flags = 0x300;
            }
            cycle_map_cell_flags(new_x, new_y, tile_flags);
        }
        actor->facing = direction;
        if (move_result == 3 && (body->tail.scratch.u_boat.aura_active == 0) && !(g_dungeon_status.flags & 0x80) &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_dragon_directional_animation(body, position, sprite, actor);
            body->action_callback.handler = 0;
            actor->flags1C |= ACTOR_REFRESH_GROUND;
        } else {
            body->action_id = ACTOR_STATE_WALK;
            body->action_callback.handler = 0;
            actor->flags1C |= ACTOR_REFRESH_GROUND;
        }
        if (g_dungeon_status.flags & 0x80) {
            body->action_timer = 0;
            return;
        }
        body->action_timer = 8;
        step_count = actor->movement_queue_state;
        if ((s32)step_count > 0) {
            body->action_timer = 8 / (s32)step_count;
        }
    }
}
