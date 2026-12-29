#include "common.h"
#include "dungeon/monster/kewne_frames.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/kewne.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "shared/actor_status_flags.h"






struct SpriteFrameState;

/* Count ticks while the checked map cell is not blocked; once the count passes 60, Kewne stops hovering and starts
 * its idle turn. */
void try_begin_kewne_idle_turn(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 tile_flags;
    u16 height_offset;
    u8 *direction_frames;

    get_offset_map_cell_value_and_flags(sprite->tile_x - 1, sprite->tile_y,
                  FACING_DIRECTION(actor->creature.facing), &tile_flags);
    if (!(tile_flags & (TILE_BLOCKED | TILE_HOVER_ONLY))) {
        actor_state->tail.scratch.kewne.idle_turn_ticks++;
        if (actor_state->tail.scratch.kewne.idle_turn_ticks >= 0x3DU) {
            actor_state->tail.scratch.kewne.idle_turn_ticks = 0x3C;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            actor_state->action_id = KEWNE_STATE_IDLE_TURN;
            actor_state->action_callback.handler = 0;
            actor_state->action_phase = 0;
            direction_frames = kewne_frame_set;
            SELECT_VIEW_FRAMES(sprite, direction_frames, actor->creature.facing);
            actor_state->tail.scratch.kewne.saved_facing = actor->creature.facing;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            height_offset = actor_state->height_offset.parts.high - actor_state->action_work.parts.high;
            actor_state->action_work.parts.high = 0;
            actor_state->action_count = 0;
            actor_state->height_offset.parts.high = height_offset;
        }
    }
}

