#include "dungeon/actor/motion.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/monster/hikewne_frames.h"

#include "dungeon/monster/hikewne.h"

/*
 * Alternates Hikewne's idle frames and moves it with its parent; when that motion ends and no floor trap goes off,
 * restores its behavior.
 */
void update_hikewne_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 *direction_table;

    direction_table = sprite->frameTable;
    if (direction_table == hikewne_direction_frames) {
        if (sprite->frame_index == 3 && sprite->frame_ticks == 1) {
            SELECT_VIEW_FRAMES(sprite, hikewne_alt_direction_frames, actor->creature.facing);
        }
    } else if (direction_table == hikewne_alt_direction_frames) {
        if (sprite->frame_index == 3 && sprite->frame_ticks == 1) {
            SELECT_VIEW_FRAMES(sprite, hikewne_direction_frames, actor->creature.facing);
        }
    }

    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_hikewne_actor_behavior;
        }
    } else if ((sprite->frameTable == hikewne_sleep_direction_frames) &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, hikewne_direction_frames, actor->creature.facing);
    }
}
