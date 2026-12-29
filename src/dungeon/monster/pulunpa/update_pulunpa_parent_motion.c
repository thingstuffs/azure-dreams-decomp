#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"

#include "dungeon/actor/motion.h"

#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa_frame_set_3.h"
#include "shared/actor_status_flags.h"

/* Moves a lifted Pulunpa with its carrier in its movement frames; when it has been put down on a tile and no floor
 * trap goes off, restores its behavior. */
void update_pulunpa_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    void *frame_table;

    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            if (body->action_data.bytes[3] != 0) {
                body->action_callback.handler = update_pulunpa_behavior;
            } else {
                body->action_callback.handler = dispatch_monster_actions_without_special;
            }
        }
        return;
    }

    frame_table = sprite->frameTable;
    if (frame_table == pulunpa_sleep_direction_frames) {
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, pulunpa_move_direction_frames, actor->creature.facing);
    } else if (frame_table == pulunpa_alternate_sleep_direction_frames) {
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, pulunpa_alternate_move_direction_frames, actor->creature.facing);
    } else {
        return;
    }

}

