#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/dir_step.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "dungeon/player.h"
#include "dungeon/globals.h"

#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/motion.h"




/* Updates the actor's position and facing relative to its parent. */
s32 update_actor_transform_from_parent(ActorRecord *state, ObjectPosition *position, Rec_D_80082E80 *tile, void *actor_body) {

    ActorRecord *actor = (ActorRecord *)actor_body;
    SVECTOR offset;
    u16 dest_x;
    u16 dest_y;
    s32 tile_mask;
    s16 ground_height;
    s32 flags;
    u16 parent_height;
    u16 parent_angle_raw;
    s32 parent_angle;
    s32 prev_parent_angle;
    u16 facing;
    s32 angle;
    u8 phase;
    u8 tile_x;
    u8 tile_y;
    SpriteFrameState *parent_data;
    ObjectPosition *parent_position;
    void *parent_body;
    ActorRecord *parent_rotation;

    tile->unk_06 = 0;
    phase = state->action_phase;
    if (phase != 0) {
        if (phase != 1) {
            return 0;
        }
    } else {
        parent_data = NODE_HEADER(actor->target)->sprite;
        if (find_flagged_record_by_id(parent_data->source, 0) == 0) {
            return 0;
        }
        state->action_phase = (u8) (state->action_phase + 1);
    }
    if (actor->hp_delta < 0) {
        clear_player_linked_action_flags();
    }
    if (actor->pending_turn_updates != 0) {
        update_actor_status_and_mp(actor);
    }
    if (actor->flags1C & 0x200000) {
        begin_actor_throw_from_attachment(state, position, tile, actor);
        return 0;
    }
    parent_body = actor->target;
    parent_data = NODE_HEADER(parent_body)->sprite;
    parent_position = NODE_HEADER(parent_body)->position;
    tile->unk_24 = (u8) parent_data->tile_x;
    tile->unk_25 = (u8) parent_data->tile_y;
    if (!(actor->flags1C & ACTOR_LIFTED)) {
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        state->action_state_flags = (u16) (state->action_state_flags & 0xFFF7);
        facing = ((ActorRecord *)actor->target)->facing;
        actor->movement_facing = facing;
        tile->unk_24 = (u8) (parent_data->tile_x + (u8)dir_step_x[(facing >> 9) & 7]);
        tile->unk_25 = (u8) (parent_data->tile_y + (u8)dir_step_y[(actor->movement_facing >> 9) & 7]);
        set_record_integer_tile_center(position, tile->unk_24, tile->unk_25);
        ground_height = sample_terrain_surface_height(((u16)position->x.w.i), ((u16)position->y.w.i), (s16) (actor->ground_height - 0x20));
        if (ground_height < 0x200) {
            state->unk_90.parts.high = 0;
            actor->ground_height = ground_height;
        }
        /* The position helper takes the actor through its byte-pointer declaration. */
        if ((find_valid_nearby_position((u8 *)actor, tile->unk_24, tile->unk_25, &dest_x, &dest_y) << 0x10) != 0) {
            tile->unk_24 = dest_x;
            tile->unk_25 = dest_y;
            set_record_integer_tile_center(position, tile->unk_24, tile->unk_25);
            flags = actor->flags1C | ACTOR_REFRESH_GROUND;
            actor->flags1C = flags;
            tile_x = tile->unk_24;
            tile_y = tile->unk_25;
            tile_mask = 0x3000;
            if (flags & ACTOR_PLAYER_SIDE) {
                tile_mask = 0x300;
            }
            cycle_map_cell_flags(tile_x, tile_y, tile_mask);
            actor->movement_queue_state = 0;
            return 1;
        }
        set_record_integer_tile_center(position, tile->unk_24, tile->unk_25);
        try_move_actor_to_valid_position(state, position, tile, actor);
        return 0;
    }
    if (resolve_record_orientation_or_fallback(parent_data->source, parent_data, &offset, 0) != 0) {
        position->x.w.i = (u16) ((u16) *lift_jitter_offsets + (parent_position->x.unsigned_parts.integer + ((u16)offset.vx)));
        position->y.w.i = (u16) ((u16) lift_jitter_offsets[1] + (parent_position->y.unsigned_parts.integer + ((u16)offset.vy)));
        parent_height = ((ActorRecord *)actor->target)->ground_height;
        actor->ground_height = parent_height;
        state->unk_90.parts.high = (s16) (((parent_position->z.unsigned_parts.integer + ((u16)offset.vz)) - parent_height) + 8);
        tile->unk_06 = 0x10;
        actor->flags1C = (actor->flags1C | ACTOR_REFRESH_GROUND);
        parent_rotation = actor->target;
        prev_parent_angle = actor->movement_facing;
        parent_angle_raw = ((u16)parent_rotation->facing);
        parent_angle = parent_rotation->facing;
        angle = (u16)actor->facing - (prev_parent_angle - parent_angle);
        actor->movement_facing = parent_angle_raw;
        actor->facing = angle;
    }
    return 0;
}
