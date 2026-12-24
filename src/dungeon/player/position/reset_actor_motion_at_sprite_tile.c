#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/position.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/actor/state_ids.h"
#include "shared/actor_status_flags.h"


/* Set the facing animation, reset actor state, and update the map entry. */
void reset_actor_motion_at_sprite_tile(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    sprite->frameTable = player_reset_motion_direction_frames;
    set_sprite_animation_frame(sprite, player_reset_motion_direction_frames[VIEW_DIRECTION(actor->facing)], 0,
        1);
    state->action_id = ACTOR_STATE_DEFEAT;
    state->action_phase = 0;
    state->action_callback.handler = 0;
    clear_player_linked_action_flags();
    actor->flags1C &= ~(ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP | ACTOR_CONFUSED | ACTOR_ANGRY);
    motion->velocity_x.v = motion->velocity_y.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}
