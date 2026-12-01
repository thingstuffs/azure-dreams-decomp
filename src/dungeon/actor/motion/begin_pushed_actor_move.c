#include "shared/dungeon_status.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/dir_step.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "dungeon/level.h"




void update_map_cell_flags_with_item_limit();                 /* extern */

/* Move the position one step in the actor's direction and update movement state. */
void begin_pushed_actor_move(void *state_in, ObjectPosition *unused, void *position_in, void *actor_in) {
    ActorRecord *state = state_in;
    SpriteFrameState *position = position_in;
    ActorRecord *actor = actor_in;
    s32 next_x;
    s32 direction_index;
    s32 tile_mask;
    s32 move_mask;

    state->action_id = 0xA;
    state->action_phase = 0;
    state->unk_8C.handler = 0;
    move_mask = 0x3000;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        move_mask = 0x300;
    }
    tile_mask = move_mask & 0xFFFF;
    update_map_cell_flags_with_item_limit(position->tile_x, position->tile_y, tile_mask);
    direction_index = (actor->movement_facing >> 8) & 0xE;
    next_x = position->tile_x + (u8)dir_step_x[direction_index >> 1];
    next_x = (u8) next_x;
    position->tile_x = next_x;
    position->tile_y = (u8) (position->tile_y + dir_step_y[direction_index >> 1]);
    cycle_map_cell_flags(position->tile_x, position->tile_y, tile_mask);
    actor->flags1C = (actor->flags1C & ~ACTOR_PUSH_PENDING);
    state->action_timer = 0x21;
    state->action_state_flags = (u16) (state->action_state_flags | 8);
    g_dungeon_status.activity_counts.parts.pending_action_count = (u16)((u16) g_dungeon_status.activity_counts.parts.pending_action_count + 1);
}
