#include "dungeon/actor/motion.h"
#include "dungeon/monster/kewne_frames.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "shared/actor_status_flags.h"

struct SpriteFrameState;


/* Follow the carrier while the actor is lifted, restoring its frames if it is awake and has MP. Once set down,
 * resume its behavior unless a floor trap goes off. */
void update_carried_monster(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_kewne_actions;
            return;
        }
    } else if (sprite->frameTable == kewne_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, kewne_direction_frames, actor->creature.facing);
    }
}
