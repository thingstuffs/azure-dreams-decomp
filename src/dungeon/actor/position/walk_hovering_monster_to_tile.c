#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/hikewne.h"


#include "dungeon/actor/spend_actor_mp_api.h"

/* Moves a hovering monster to its tile. On arrival it pays the MP of a step, its status effects run on, and unless a
 * floor trap takes over it goes back to its behaviour. In fast turns it is put at hover height at once. */
void walk_hovering_monster_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_hikewne_actor_behavior;
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.parts.high = HOVER_HEIGHT;
            }
        }
    } else if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
    }
}
