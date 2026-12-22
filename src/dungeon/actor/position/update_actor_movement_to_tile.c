#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"

typedef struct ObjA0 ObjA0;
typedef struct Motion Motion;
typedef struct TilePos TilePos;
typedef struct ObjA3 ObjA3;


/* Update motion toward the target tile and finalize movement when the countdown expires. */
s32 update_actor_movement_to_tile(ActorRecord *move_state, struct ObjectPosition *motion, void *target_tile_arg, ActorRecord *actor) {
    Rec_D_80082E80 *target_tile = target_tile_arg;
    s16 frames_left;
    u16 new_height;
    s32 tile_x;
    s32 scaled_x;
    s32 adjusted_x;
    s32 adjusted_y;

    if (g_dungeon_status.flags & 0x80) {
        move_state->action_timer = 0;
    }
    frames_left = move_state->action_timer;
    if (frames_left != 0) {
        tile_x = target_tile->unk_24;
        scaled_x = tile_x << 6;
        adjusted_x = motion->x.w.i - 0x20 + scaled_x;
        adjusted_x -= scaled_x;
        motion->velocity_x.v =
            (((s32)((scaled_x - adjusted_x) << 0x10)) /
                  frames_left);
        adjusted_y = motion->y.w.i;
        adjusted_y -= 0x20;
        motion->velocity_y.v =
            (((s32)(((target_tile->unk_25 << 6) - adjusted_y)
                         << 0x10)) /
                  move_state->action_timer);
    }
    move_state->action_timer--;
    if ((s16)move_state->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, target_tile->unk_24,
                      target_tile->unk_25);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        if (g_dungeon_status.flags & 0x80) {
            actor->flags1C &= ACTOR_REFRESH_GROUND_CLEAR_MASK;
            new_height = sample_terrain_surface_height(tile_center(target_tile->unk_24),
                tile_center(target_tile->unk_25),
                actor->ground_height - 0x20);
            move_state->height_offset.parts.high =
                move_state->height_offset.parts.high +
                      (actor->ground_height - new_height);
            actor->ground_height = new_height;
            if (!(actor->flags1C & ACTOR_HOVERING)) {
                move_state->height_offset.value = 0;
            }
        }
        return 1;
    }
    return 0;
}
