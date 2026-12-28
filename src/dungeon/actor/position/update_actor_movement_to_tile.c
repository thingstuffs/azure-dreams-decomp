#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

typedef struct ObjA0 ObjA0;
typedef struct Motion Motion;
typedef struct TilePos TilePos;
typedef struct ObjA3 ObjA3;


/* Update motion toward the target tile and finalize movement when the countdown expires. */
s32 update_actor_movement_to_tile(ActorRecord *move_state, struct ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 frames_left;
    u16 new_height;

    if (g_dungeon_status.flags & TURN_FAST) {
        move_state->action_timer = 0;
    }
    frames_left = move_state->action_timer;
    if (frames_left != 0) {
        motion->velocity_x.v = (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 0x10) / frames_left;
        motion->velocity_y.v =
            (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 0x10) / move_state->action_timer;
    }
    move_state->action_timer--;
    if (move_state->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x,
                      sprite->tile_y);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        if (g_dungeon_status.flags & TURN_FAST) {
            actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            new_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                tile_center(sprite->tile_y),
                actor->creature.ground_height - HEIGHT_STEP);
            move_state->height_offset.parts.high =
                move_state->height_offset.parts.high +
                      (actor->creature.ground_height - new_height);
            actor->creature.ground_height = new_height;
            if (!(actor->creature.state_flags & ACTOR_HOVERING)) {
                move_state->height_offset.value = 0;
            }
        }
        return 1;
    }
    return 0;
}
