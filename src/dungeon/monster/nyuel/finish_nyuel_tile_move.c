#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"

typedef struct ObjA0 ObjA0;
typedef struct Motion Motion;
typedef struct TilePos TilePos;
#include "shared/entity.h"
#include "dungeon/actor/position.h"
#include "dungeon/monster/nyuel.h"

#include "dungeon/actor/spell_resource_ids_g01008.h"


/* Walks Nyuel to its tile; on arrival spends 3/256 MP, ticks its statuses and, after the floor trap check, returns it
 * to its behavior. */
void walk_monster_to_tile_at_lower_cost(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, 3);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_nyuel_behavior;
            body->height_offset.value = 0;
        }
    }
}
