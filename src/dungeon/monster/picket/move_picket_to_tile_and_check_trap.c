#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/picket.h"


#include "dungeon/actor/spend_actor_mp_api.h"

/*
 * Moves Picket to its tile; on arrival spends MP, advances status timers and, unless a floor trap goes off, resumes
 * its behavior. Fast turns keep it on the ground.
 */
void move_picket_to_tile_and_check_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, 3);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = &update_picket_behavior;
        body->height_offset.value = 0;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = 0;
    }
}
