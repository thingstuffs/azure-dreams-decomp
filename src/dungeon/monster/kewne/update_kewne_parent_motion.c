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


/* Update actor and entity state after checking the map object. */
void update_kewne_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (update_actor_transform_from_parent(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = kewne_action_resume_address;
            return;
        }
    } else if (sprite->frameTable == kewne_frame_set_1 &&
               !(actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        sprite->frameTable = kewne_direction_frames;
        select_sprite_entry(sprite,
                      kewne_direction_frames[VIEW_DIRECTION(actor->facing)],
                      0);
    }
}
