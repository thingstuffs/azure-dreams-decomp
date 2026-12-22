#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/player.h"
#include "shared/actor_status_flags.h"

extern u8 D_800DCF58[9];

/* Updates a spinning movement sequence and restores the actor's original rotation. */
void update_player_random_warp(ActorRecord *motion, ObjectPosition *position, SpriteFrameState *tile, ActorRecord *actor) {
    register s32 flags_mask;
    s32 state;
    s32 height_offset;
    s32 actor_flags;
    u16 ticks_left;

    state = motion->action_phase;
    switch (state) {
    case 0:
        actor->movement_facing = actor->facing & 0xFFF;
        actor->flags1C &= 0xFFFEFFFF;
        motion->action_phase++;
    /* fallthrough */
    case 1:
        actor->facing += 0x200;
        position->velocity_z.v += 0xFFFF0000;
        ticks_left = motion->action_timer - 1;
        motion->action_timer = ticks_left;
        if ((ticks_left << 16) > 0) {
            return;
        }
        position->velocity_z.v = 0;
        set_record_integer_tile_center(position, tile->tile_x, tile->tile_y);
        height_offset = -0x400;
        actor->ground_height = sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i,
                                       (D_800DCF58[0] = 1, height_offset));
        motion->height_offset.parts.high = -0x200;
        motion->action_timer = 0x10;
        motion->action_state_flags &= 0xFFF7;
        motion->action_phase++;
        return;
    case 2:
        actor->facing += 0x200;
        if (motion->unk_A0.parts.high & 0x10) {
            motion->action_timer = 0x20;
            motion->action_phase++;
        }
        return;
    case 3:
        actor->facing += 0x200;
        if ((actor->facing & 0xFFF) != (actor->movement_facing & 0xFFF)) {
            return;
        }
        cycle_map_cell_flags(tile->tile_x, tile->tile_y,
                      (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        flags_mask = 0xFFFEFFFF;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor_flags = actor->flags1C & flags_mask;
        actor->facing = actor->movement_facing;
        actor->flags1C = actor_flags;
        restore_player_control_callback(motion, actor);

        return;
    default:
        return;
    }
}
