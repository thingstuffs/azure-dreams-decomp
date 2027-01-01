#include "dungeon/actor/motion.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "dungeon/data.h"

#include "dungeon/monster/u_boat.h"
#include "shared/actor_status_flags.h"

/* Follow the carrier and leave the sleep pose when awake with MP. After placement, resume normal behaviour unless a
 * trap springs. */
void update_carried_u_boat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_u_boat_turn;
            return;
        }
    } else if (sprite->frameTable == uboat_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        u8 *direction_frames;

        direction_frames = uboat_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_frames, actor->creature.facing);
        if (body->tail.scratch.u_boat.sprite_copy_count == 0) {
            create_owner_linked_directional_object(body, position, sprite);
        }
    }
}
